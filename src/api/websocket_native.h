#pragma once

#ifdef HAVE_NATIVE_WEBSOCKETS

#include <vector>
#include <string>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <winhttp.h>
typedef SOCKET socket_t;
#define INVALID_SOCKET_VALUE INVALID_SOCKET
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef int socket_t;
#define INVALID_SOCKET_VALUE -1
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

namespace api {

class NativeWebSocketServer {
public:
    using MessageCallback = std::function<void(int client_id, const std::string& message)>;
    using ConnectionCallback = std::function<void(int client_id, bool connected)>;

    NativeWebSocketServer();
    ~NativeWebSocketServer();

    bool initialize(int port);
    void shutdown();
    bool sendMessage(int client_id, const std::string& message);
    void broadcastMessage(const std::string& message);
    
    void setMessageCallback(MessageCallback callback) { message_callback_ = callback; }
    void setConnectionCallback(ConnectionCallback callback) { connection_callback_ = callback; }

private:
    void serverThread();
    void clientThread(socket_t client_socket, int client_id);
    std::string performWebSocketHandshake(const std::string& request);
    std::vector<uint8_t> createWebSocketFrame(const std::string& message);
    std::string parseWebSocketFrame(const std::vector<uint8_t>& data);

    socket_t listen_socket_;
    std::vector<socket_t> client_sockets_;
    std::mutex clients_mutex_;
    std::thread server_thread_;
    std::atomic<bool> running_;
    std::atomic<int> next_client_id_;

    MessageCallback message_callback_;
    ConnectionCallback connection_callback_;

    int port_;
};

} // namespace api

#endif // HAVE_NATIVE_WEBSOCKETS