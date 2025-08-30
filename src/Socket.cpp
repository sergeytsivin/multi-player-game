#include "Socket.h"
#include <iostream>
#include <cstring>

namespace network {

// Static initialization flag
static bool s_initialized = false;

// Constructor
Socket::Socket(SocketType type)
    : m_handle(SOCKET_ERROR_RETURN), m_type(type), m_lastError(SocketError::None) {
}

// Destructor
Socket::~Socket() {
    Close();
}

// Initialize socket library (required for Windows)
bool Socket::Initialize() {
    if (s_initialized) {
        return true;
    }

#ifdef _WIN32
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "WSAStartup failed: " << result << std::endl;
        return false;
    }
#endif

    s_initialized = true;
    return true;
}

// Cleanup socket library
void Socket::Cleanup() {
    if (!s_initialized) {
        return;
    }

#ifdef _WIN32
    WSACleanup();
#endif

    s_initialized = false;
}

// Create a socket
bool Socket::Create() {
    // Make sure socket library is initialized
    if (!s_initialized && !Initialize()) {
        SetLastError(SocketError::InitializationFailed);
        return false;
    }

    // Close existing socket if open
    if (m_handle != SOCKET_ERROR_RETURN) {
        Close();
    }

    // Create the socket
    int type = (m_type == SocketType::TCP) ? SOCK_STREAM : SOCK_DGRAM;
    int protocol = (m_type == SocketType::TCP) ? IPPROTO_TCP : IPPROTO_UDP;
    
    m_handle = socket(AF_INET, type, protocol);
    
    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::CreationFailed);
        return false;
    }

    return true;
}

// Bind the socket to an address and port
bool Socket::Bind(const std::string& address, int port) {
    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::BindFailed);
        return false;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    
    if (address.empty() || address == "0.0.0.0") {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        addr.sin_addr.s_addr = inet_addr(address.c_str());
    }

    int result = bind(m_handle, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    
    if (result != 0) {
        SetLastError(SocketError::BindFailed);
        return false;
    }

    return true;
}

// Listen for incoming connections (TCP only)
bool Socket::Listen(int backlog) {
    if (m_type != SocketType::TCP) {
        SetLastError(SocketError::ListenFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::ListenFailed);
        return false;
    }

    int result = listen(m_handle, backlog);
    
    if (result != 0) {
        SetLastError(SocketError::ListenFailed);
        return false;
    }

    return true;
}

// Accept an incoming connection (TCP only)
std::shared_ptr<Socket> Socket::Accept() {
    if (m_type != SocketType::TCP) {
        SetLastError(SocketError::AcceptFailed);
        return nullptr;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::AcceptFailed);
        return nullptr;
    }

    sockaddr_in addr;
    socklen_t addrLen = sizeof(addr);
    
    SocketHandle clientHandle = accept(m_handle, reinterpret_cast<sockaddr*>(&addr), &addrLen);
    
    if (clientHandle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::AcceptFailed);
        return nullptr;
    }

    // Create a new socket object for the client
    std::shared_ptr<Socket> clientSocket = std::make_shared<Socket>(SocketType::TCP);
    clientSocket->m_handle = clientHandle;
    
    return clientSocket;
}

// Connect to a remote host (TCP only)
bool Socket::Connect(const std::string& address, int port) {
    if (m_type != SocketType::TCP) {
        SetLastError(SocketError::ConnectFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::ConnectFailed);
        return false;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = inet_addr(address.c_str());

    int result = connect(m_handle, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    
    if (result != 0) {
        SetLastError(SocketError::ConnectFailed);
        return false;
    }

    return true;
}

// Send data to a specific address and port (UDP only)
bool Socket::SendTo(const std::vector<uint8_t>& data, const std::string& address, int port) {
    if (m_type != SocketType::UDP) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = inet_addr(address.c_str());

    int result = sendto(m_handle, 
                        reinterpret_cast<const char*>(data.data()), 
                        static_cast<int>(data.size()), 
                        0, 
                        reinterpret_cast<sockaddr*>(&addr), 
                        sizeof(addr));
    
    if (result == -1) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    return true;
}

// Receive data from any address and port (UDP only)
bool Socket::ReceiveFrom(std::vector<uint8_t>& data, std::string& address, int& port, size_t maxSize) {
    if (m_type != SocketType::UDP) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    // Resize the data buffer
    data.resize(maxSize);

    sockaddr_in addr;
    socklen_t addrLen = sizeof(addr);
    
    int result = recvfrom(m_handle, 
                          reinterpret_cast<char*>(data.data()), 
                          static_cast<int>(data.size()), 
                          0, 
                          reinterpret_cast<sockaddr*>(&addr), 
                          &addrLen);
    
    if (result == -1) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    // Resize the data buffer to the actual size received
    data.resize(result);

    // Get the sender's address and port
    address = inet_ntoa(addr.sin_addr);
    port = ntohs(addr.sin_port);

    return true;
}

// Send data (TCP only)
bool Socket::Send(const std::vector<uint8_t>& data) {
    if (m_type != SocketType::TCP) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    int result = send(m_handle, 
                      reinterpret_cast<const char*>(data.data()), 
                      static_cast<int>(data.size()), 
                      0);
    
    if (result == -1) {
        SetLastError(SocketError::SendFailed);
        return false;
    }

    return true;
}

// Receive data (TCP only)
bool Socket::Receive(std::vector<uint8_t>& data, size_t maxSize) {
    if (m_type != SocketType::TCP) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    if (m_handle == SOCKET_ERROR_RETURN) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    // Resize the data buffer
    data.resize(maxSize);

    int result = recv(m_handle, 
                      reinterpret_cast<char*>(data.data()), 
                      static_cast<int>(data.size()), 
                      0);
    
    if (result == -1) {
        SetLastError(SocketError::ReceiveFailed);
        return false;
    }

    // Resize the data buffer to the actual size received
    data.resize(result);

    return true;
}

// Set socket to non-blocking mode
bool Socket::SetNonBlocking(bool nonBlocking) {
    if (m_handle == SOCKET_ERROR_RETURN) {
        return false;
    }

#ifdef _WIN32
    u_long mode = nonBlocking ? 1 : 0;
    return (ioctlsocket(m_handle, FIONBIO, &mode) == 0);
#else
    int flags = fcntl(m_handle, F_GETFL, 0);
    if (flags == -1) {
        return false;
    }

    if (nonBlocking) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

    return (fcntl(m_handle, F_SETFL, flags) == 0);
#endif
}

// Close the socket
void Socket::Close() {
    if (m_handle != SOCKET_ERROR_RETURN) {
#ifdef _WIN32
        closesocket(m_handle);
#else
        close(m_handle);
#endif
        m_handle = SOCKET_ERROR_RETURN;
    }
}

// Get last error
SocketError Socket::GetLastError() const {
    return m_lastError;
}

// Get error string
std::string Socket::GetErrorString() const {
    switch (m_lastError) {
        case SocketError::None:
            return "No error";
        case SocketError::InitializationFailed:
            return "Socket initialization failed";
        case SocketError::CreationFailed:
            return "Socket creation failed";
        case SocketError::BindFailed:
            return "Socket bind failed";
        case SocketError::ListenFailed:
            return "Socket listen failed";
        case SocketError::AcceptFailed:
            return "Socket accept failed";
        case SocketError::ConnectFailed:
            return "Socket connect failed";
        case SocketError::SendFailed:
            return "Socket send failed";
        case SocketError::ReceiveFailed:
            return "Socket receive failed";
        case SocketError::CloseError:
            return "Socket close error";
        default:
            return "Unknown error";
    }
}

// Get socket handle
SocketHandle Socket::GetHandle() const {
    return m_handle;
}

// Set last error
void Socket::SetLastError(SocketError error) {
    m_lastError = error;
}

} // namespace network