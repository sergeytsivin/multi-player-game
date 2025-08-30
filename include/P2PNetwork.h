#pragma once

#include "Socket.h"
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>
#include <memory>

namespace network {

// Structure to represent a peer
struct Peer {
    std::string address;
    int port;
    std::string name;
    bool isConnected;
    
    Peer() : port(0), isConnected(false) {}
    
    Peer(const std::string& addr, int p, const std::string& n = "")
        : address(addr), port(p), name(n), isConnected(true) {}
    
    bool operator==(const Peer& other) const {
        return address == other.address && port == other.port;
    }
    
    bool operator<(const Peer& other) const {
        if (address != other.address) {
            return address < other.address;
        }
        return port < other.port;
    }
};

// Message types for peer-to-peer communication
enum class MessageType : uint8_t {
    Discovery,       // Broadcast to discover peers
    DiscoveryReply,  // Reply to discovery message
    GameState,       // Game state update
    PlayerAction,    // Player action (movement, shooting)
    Disconnect       // Peer disconnection
};

// Callback types
using MessageReceivedCallback = std::function<void(const Peer&, MessageType, const std::vector<uint8_t>&)>;
using PeerStatusCallback = std::function<void(const Peer&, bool)>; // bool = isConnected

// P2P Network class
class P2PNetwork {
public:
    // Constructor and destructor
    P2PNetwork();
    ~P2PNetwork();
    
    // Disable copy constructor and assignment operator
    P2PNetwork(const P2PNetwork&) = delete;
    P2PNetwork& operator=(const P2PNetwork&) = delete;
    
    // Initialize the network
    bool Initialize(int port, const std::string& playerName);
    
    // Start and stop the network
    bool Start();
    void Stop();
    
    // Discover peers on the local network
    void DiscoverPeers();
    
    // Send a message to a specific peer
    bool SendToPeer(const Peer& peer, MessageType type, const std::vector<uint8_t>& data);
    
    // Broadcast a message to all connected peers
    void Broadcast(MessageType type, const std::vector<uint8_t>& data);
    
    // Get the list of connected peers
    std::vector<Peer> GetPeers() const;
    
    // Set callbacks
    void SetMessageReceivedCallback(MessageReceivedCallback callback);
    void SetPeerStatusCallback(PeerStatusCallback callback);
    
    // Get local player information
    const std::string& GetPlayerName() const;
    int GetPort() const;
    
private:
    // Network thread function
    void NetworkThreadFunc();
    
    // Process received messages
    void ProcessMessage(const std::string& senderAddress, int senderPort, const std::vector<uint8_t>& data);
    
    // Send a discovery message
    void SendDiscoveryMessage();
    
    // Send a discovery reply message
    void SendDiscoveryReply(const std::string& address, int port);
    
    // Add a peer to the list
    void AddPeer(const Peer& peer);
    
    // Remove a peer from the list
    void RemovePeer(const Peer& peer);
    
    // Check if a peer is already in the list
    bool IsPeerInList(const Peer& peer) const;
    
    // Socket for communication
    std::unique_ptr<Socket> m_socket;
    
    // Local player information
    std::string m_playerName;
    int m_port;
    
    // List of connected peers
    std::map<Peer, std::chrono::steady_clock::time_point> m_peers;
    mutable std::mutex m_peersMutex;
    
    // Network thread
    std::thread m_networkThread;
    std::atomic<bool> m_running;
    
    // Callbacks
    MessageReceivedCallback m_messageReceivedCallback;
    PeerStatusCallback m_peerStatusCallback;
    
    // Broadcast address
    static const std::string BROADCAST_ADDRESS;
    
    // Discovery interval (in milliseconds)
    static const int DISCOVERY_INTERVAL_MS = 5000;
    
    // Peer timeout (in milliseconds)
    static const int PEER_TIMEOUT_MS = 15000;
};

} // namespace network