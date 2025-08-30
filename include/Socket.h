#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>

// Platform-specific includes
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef SOCKET SocketHandle;
    #define SOCKET_ERROR_RETURN INVALID_SOCKET
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <errno.h>
    typedef int SocketHandle;
    #define SOCKET_ERROR_RETURN -1
#endif

namespace network {

// Socket error codes
enum class SocketError {
    None,
    InitializationFailed,
    CreationFailed,
    BindFailed,
    ListenFailed,
    AcceptFailed,
    ConnectFailed,
    SendFailed,
    ReceiveFailed,
    CloseError
};

// Socket type
enum class SocketType {
    TCP,
    UDP
};

// Socket class for cross-platform socket operations
class Socket {
public:
    // Constructor and destructor
    Socket(SocketType type = SocketType::UDP);
    ~Socket();

    // Disable copy constructor and assignment operator
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    // Initialize socket library (required for Windows)
    static bool Initialize();
    static void Cleanup();

    // Socket operations
    bool Create();
    bool Bind(const std::string& address, int port);
    bool Listen(int backlog = 5);
    std::shared_ptr<Socket> Accept();
    bool Connect(const std::string& address, int port);
    
    // UDP-specific operations
    bool SendTo(const std::vector<uint8_t>& data, const std::string& address, int port);
    bool ReceiveFrom(std::vector<uint8_t>& data, std::string& address, int& port, size_t maxSize = 1024);
    
    // TCP-specific operations
    bool Send(const std::vector<uint8_t>& data);
    bool Receive(std::vector<uint8_t>& data, size_t maxSize = 1024);
    
    // Set socket to non-blocking mode
    bool SetNonBlocking(bool nonBlocking);
    
    // Close the socket
    void Close();
    
    // Get last error
    SocketError GetLastError() const;
    std::string GetErrorString() const;
    
    // Get socket handle
    SocketHandle GetHandle() const;

private:
    SocketHandle m_handle;
    SocketType m_type;
    SocketError m_lastError;
    
    // Set last error
    void SetLastError(SocketError error);
};

} // namespace network