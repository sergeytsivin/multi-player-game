#include "P2PNetwork.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <cstring>
#include <algorithm>

namespace network {

// Static constants
const std::string P2PNetwork::BROADCAST_ADDRESS = "255.255.255.255";

// Constructor
P2PNetwork::P2PNetwork()
    : m_port(0), m_running(false) {
}

// Destructor
P2PNetwork::~P2PNetwork() {
    Stop();
}

// Initialize the network
bool P2PNetwork::Initialize(int port, const std::string& playerName) {
    m_port = port;
    m_playerName = playerName;
    
    // Create UDP socket
    m_socket = std::make_unique<Socket>(SocketType::UDP);
    
    if (!m_socket->Create()) {
        std::cerr << "Failed to create socket: " << m_socket->GetErrorString() << std::endl;
        return false;
    }
    
    // Enable broadcast
#ifdef _WIN32
    char broadcast = 1;
    if (setsockopt(m_socket->GetHandle(), SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)) < 0) {
        std::cerr << "Failed to set socket broadcast option" << std::endl;
        return false;
    }
#else
    int broadcast = 1;
    if (setsockopt(m_socket->GetHandle(), SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)) < 0) {
        std::cerr << "Failed to set socket broadcast option" << std::endl;
        return false;
    }
#endif
    
    // Bind to port
    if (!m_socket->Bind("0.0.0.0", m_port)) {
        std::cerr << "Failed to bind socket: " << m_socket->GetErrorString() << std::endl;
        return false;
    }
    
    // Set non-blocking mode
    if (!m_socket->SetNonBlocking(true)) {
        std::cerr << "Failed to set socket to non-blocking mode" << std::endl;
        return false;
    }
    
    return true;
}

// Start the network
bool P2PNetwork::Start() {
    if (m_running) {
        return true;
    }
    
    m_running = true;
    
    // Start network thread
    m_networkThread = std::thread(&P2PNetwork::NetworkThreadFunc, this);
    
    // Send initial discovery message
    SendDiscoveryMessage();
    
    return true;
}

// Stop the network
void P2PNetwork::Stop() {
    if (!m_running) {
        return;
    }
    
    // Send disconnect message to all peers
    std::vector<uint8_t> emptyData;
    Broadcast(MessageType::Disconnect, emptyData);
    
    // Stop network thread
    m_running = false;
    
    if (m_networkThread.joinable()) {
        m_networkThread.join();
    }
    
    // Close socket
    m_socket->Close();
    
    // Clear peer list
    std::lock_guard<std::mutex> lock(m_peersMutex);
    m_peers.clear();
}

// Discover peers on the local network
void P2PNetwork::DiscoverPeers() {
    SendDiscoveryMessage();
}

// Send a message to a specific peer
bool P2PNetwork::SendToPeer(const Peer& peer, MessageType type, const std::vector<uint8_t>& data) {
    if (!m_running || !m_socket) {
        return false;
    }
    
    // Create message buffer
    std::vector<uint8_t> message;
    message.push_back(static_cast<uint8_t>(type));
    
    // Add data to message
    message.insert(message.end(), data.begin(), data.end());
    
    // Send message
    return m_socket->SendTo(message, peer.address, peer.port);
}

// Broadcast a message to all connected peers
void P2PNetwork::Broadcast(MessageType type, const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(m_peersMutex);
    
    for (const auto& peerEntry : m_peers) {
        SendToPeer(peerEntry.first, type, data);
    }
}

// Get the list of connected peers
std::vector<Peer> P2PNetwork::GetPeers() const {
    std::lock_guard<std::mutex> lock(m_peersMutex);
    
    std::vector<Peer> peers;
    for (const auto& peerEntry : m_peers) {
        peers.push_back(peerEntry.first);
    }
    
    return peers;
}

// Set message received callback
void P2PNetwork::SetMessageReceivedCallback(MessageReceivedCallback callback) {
    m_messageReceivedCallback = callback;
}

// Set peer status callback
void P2PNetwork::SetPeerStatusCallback(PeerStatusCallback callback) {
    m_peerStatusCallback = callback;
}

// Get local player name
const std::string& P2PNetwork::GetPlayerName() const {
    return m_playerName;
}

// Get local port
int P2PNetwork::GetPort() const {
    return m_port;
}

// Network thread function
void P2PNetwork::NetworkThreadFunc() {
    auto lastDiscoveryTime = std::chrono::steady_clock::now();
    
    while (m_running) {
        // Check for incoming messages
        std::vector<uint8_t> data;
        std::string senderAddress;
        int senderPort = 0;
        
        if (m_socket->ReceiveFrom(data, senderAddress, senderPort)) {
            ProcessMessage(senderAddress, senderPort, data);
        }
        
        // Send discovery message periodically
        auto currentTime = std::chrono::steady_clock::now();
        auto timeSinceLastDiscovery = std::chrono::duration_cast<std::chrono::milliseconds>(
            currentTime - lastDiscoveryTime).count();
        
        if (timeSinceLastDiscovery >= DISCOVERY_INTERVAL_MS) {
            SendDiscoveryMessage();
            lastDiscoveryTime = currentTime;
        }
        
        // Check for peer timeouts
        {
            std::lock_guard<std::mutex> lock(m_peersMutex);
            
            auto it = m_peers.begin();
            while (it != m_peers.end()) {
                auto timeSinceLastMessage = std::chrono::duration_cast<std::chrono::milliseconds>(
                    currentTime - it->second).count();
                
                if (timeSinceLastMessage >= PEER_TIMEOUT_MS) {
                    // Peer timed out
                    if (m_peerStatusCallback) {
                        m_peerStatusCallback(it->first, false);
                    }
                    
                    it = m_peers.erase(it);
                } else {
                    ++it;
                }
            }
        }
        
        // Sleep to avoid high CPU usage
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// Process received messages
void P2PNetwork::ProcessMessage(const std::string& senderAddress, int senderPort, const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return;
    }
    
    // Extract message type
    MessageType type = static_cast<MessageType>(data[0]);
    
    // Extract message data (skip the first byte which is the message type)
    std::vector<uint8_t> messageData(data.begin() + 1, data.end());
    
    // Create peer object
    Peer sender(senderAddress, senderPort);
    
    // Update peer timestamp or add to list
    bool isNewPeer = false;
    {
        std::lock_guard<std::mutex> lock(m_peersMutex);
        
        auto it = m_peers.find(sender);
        if (it != m_peers.end()) {
            // Update timestamp
            it->second = std::chrono::steady_clock::now();
        } else if (type == MessageType::Discovery || type == MessageType::DiscoveryReply) {
            // Add new peer
            if (!messageData.empty()) {
                // Extract player name from message data
                sender.name = std::string(reinterpret_cast<const char*>(messageData.data()), messageData.size());
            }
            
            m_peers[sender] = std::chrono::steady_clock::now();
            isNewPeer = true;
        }
    }
    
    // Handle message based on type
    switch (type) {
        case MessageType::Discovery:
            // Reply to discovery message
            SendDiscoveryReply(senderAddress, senderPort);
            break;
            
        case MessageType::DiscoveryReply:
            // Already handled above (added to peer list)
            break;
            
        case MessageType::Disconnect:
            // Remove peer from list
            RemovePeer(sender);
            break;
            
        default:
            // Forward message to callback
            if (m_messageReceivedCallback) {
                m_messageReceivedCallback(sender, type, messageData);
            }
            break;
    }
    
    // Notify about new peer
    if (isNewPeer && m_peerStatusCallback) {
        m_peerStatusCallback(sender, true);
    }
}

// Send a discovery message
void P2PNetwork::SendDiscoveryMessage() {
    // Create message with player name
    std::vector<uint8_t> data(m_playerName.begin(), m_playerName.end());
    
    // Send to broadcast address
    m_socket->SendTo(std::vector<uint8_t>{static_cast<uint8_t>(MessageType::Discovery)}, BROADCAST_ADDRESS, m_port);
    
    // Also send to localhost for testing on the same machine
    m_socket->SendTo(std::vector<uint8_t>{static_cast<uint8_t>(MessageType::Discovery)}, "127.0.0.1", m_port);
}

// Send a discovery reply message
void P2PNetwork::SendDiscoveryReply(const std::string& address, int port) {
    // Create message with player name
    std::vector<uint8_t> nameData(m_playerName.begin(), m_playerName.end());
    
    // Create message buffer
    std::vector<uint8_t> message;
    message.push_back(static_cast<uint8_t>(MessageType::DiscoveryReply));
    
    // Add player name to message
    message.insert(message.end(), nameData.begin(), nameData.end());
    
    // Send message
    m_socket->SendTo(message, address, port);
}

// Add a peer to the list
void P2PNetwork::AddPeer(const Peer& peer) {
    std::lock_guard<std::mutex> lock(m_peersMutex);
    
    if (m_peers.find(peer) == m_peers.end()) {
        m_peers[peer] = std::chrono::steady_clock::now();
        
        if (m_peerStatusCallback) {
            m_peerStatusCallback(peer, true);
        }
    }
}

// Remove a peer from the list
void P2PNetwork::RemovePeer(const Peer& peer) {
    std::lock_guard<std::mutex> lock(m_peersMutex);
    
    auto it = m_peers.find(peer);
    if (it != m_peers.end()) {
        m_peers.erase(it);
        
        if (m_peerStatusCallback) {
            m_peerStatusCallback(peer, false);
        }
    }
}

// Check if a peer is already in the list
bool P2PNetwork::IsPeerInList(const Peer& peer) const {
    std::lock_guard<std::mutex> lock(m_peersMutex);
    return m_peers.find(peer) != m_peers.end();
}

} // namespace network