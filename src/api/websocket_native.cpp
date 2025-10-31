#include "websocket_native.h"

#ifdef HAVE_NATIVE_WEBSOCKETS

#include <iostream>
#include <sstream>
#include <algorithm>
#ifdef HAVE_BORINGSSL
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#endif
#ifdef _WIN32
#define NOMINMAX  // Prevent min/max macro conflicts
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib, "crypt32.lib")
#define close_socket closesocket
#define get_socket_error() WSAGetLastError()
#else
#include <errno.h>
#include <netinet/tcp.h>
#define close_socket close
#define get_socket_error() errno
#endif

namespace api {

NativeWebSocketServer::NativeWebSocketServer()
    : listen_socket_(INVALID_SOCKET)
    , running_(false)
    , next_client_id_(1)
    , port_(0) {

#ifdef _WIN32
    // Initialize Winsock
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

NativeWebSocketServer::~NativeWebSocketServer() {
    shutdown();
#ifdef _WIN32
    WSACleanup();
#endif
}

bool NativeWebSocketServer::initialize(int port) {
    port_ = port;
    
    // Create socket
    listen_socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket_ == INVALID_SOCKET) {
        return false;
    }
    
    // Bind socket
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(listen_socket_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        close_socket(listen_socket_);
        return false;
    }

    // Listen
    if (listen(listen_socket_, SOMAXCONN) == SOCKET_ERROR) {
        close_socket(listen_socket_);
        return false;
    }
    
    running_ = true;
    server_thread_ = std::thread(&NativeWebSocketServer::serverThread, this);
    
    return true;
}

void NativeWebSocketServer::shutdown() {
    running_ = false;
    
    if (listen_socket_ != INVALID_SOCKET) {
        close_socket(listen_socket_);
        listen_socket_ = INVALID_SOCKET;
    }
    
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (socket_t client : client_sockets_) {
            close_socket(client);
        }
        client_sockets_.clear();
    }
    
    if (server_thread_.joinable()) {
        server_thread_.join();
    }
}

bool NativeWebSocketServer::sendMessage(int client_id, const std::string& message) {
    // Simple implementation - broadcast to all clients for now
    broadcastMessage(message);
    return true;
}

void NativeWebSocketServer::broadcastMessage(const std::string& message) {
    auto frame = createWebSocketFrame(message);
    
    std::lock_guard<std::mutex> lock(clients_mutex_);
    for (auto it = client_sockets_.begin(); it != client_sockets_.end();) {
        socket_t client = *it;
        int result = send(client, (const char*)frame.data(), (int)frame.size(), 0);
        if (result == SOCKET_ERROR) {
            close_socket(client);
            it = client_sockets_.erase(it);
        } else {
            ++it;
        }
    }
}

void NativeWebSocketServer::serverThread() {
    while (running_) {
        socket_t client_socket = accept(listen_socket_, nullptr, nullptr);
        if (client_socket != INVALID_SOCKET) {
            int client_id = next_client_id_++;

            // Don't add to client_sockets_ yet - let clientThread do it after handshake
            std::thread client_thread(&NativeWebSocketServer::clientThread, this, client_socket, client_id);
            client_thread.detach();
        }
    }
}

void NativeWebSocketServer::clientThread(socket_t client_socket, int client_id) {
    char buffer[4096];

    std::cout << "[DEBUG] Client " << client_id << " thread started" << std::endl;

    // Set TCP_NODELAY to disable Nagle's algorithm (important for WebSocket)
    int flag = 1;
    setsockopt(client_socket, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(int));

    // Perform WebSocket handshake
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    std::cout << "[DEBUG] Received " << bytes_received << " bytes from client " << client_id << std::endl;

    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        std::string request(buffer);

        // Print first 300 chars of request
        std::cout << "[DEBUG] Request:" << std::endl;
        std::cout << request.substr(0, std::min(300, (int)request.length())) << std::endl;

        std::string response = performWebSocketHandshake(request);

        std::cout << "[DEBUG] Handshake response length: " << response.length() << std::endl;
        if (response.empty()) {
            std::cout << "[ERROR] Handshake failed - empty response!" << std::endl;
        } else {
            std::cout << "[DEBUG] Response:" << std::endl << response << "[END RESPONSE]" << std::endl;
        }

        if (!response.empty()) {
            int sent = send(client_socket, response.c_str(), (int)response.length(), 0);
            std::cout << "[DEBUG] Sent " << sent << " bytes to client " << client_id << std::endl;

            if (sent == SOCKET_ERROR) {
                std::cout << "[ERROR] Failed to send handshake response, error: " << get_socket_error() << std::endl;
            } else {
                std::cout << "[SUCCESS] Handshake sent successfully" << std::endl;

                // DON'T add to client list yet! Wait until we're ready to receive
                std::cout << "[DEBUG] Handshake complete, about to start receiving" << std::endl;
            }

            // Handle messages - enter loop IMMEDIATELY
            std::cout << "[DEBUG] Entering message loop for client " << client_id << std::endl;

            // Add socket to broadcast list NOW so it receives heartbeats
            {
                std::lock_guard<std::mutex> lock(clients_mutex_);
                client_sockets_.push_back(client_socket);
            }
            std::cout << "[DEBUG] Socket added to client list, will receive broadcasts" << std::endl;

            if (connection_callback_) {
                connection_callback_(client_id, true);
            }

            while (running_) {
                bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
                if (bytes_received <= 0) {
                    int error = get_socket_error();
                    std::cout << "[DEBUG] Client " << client_id << " recv returned " << bytes_received
                              << ", error: " << error << std::endl;
                    break;
                }

                std::cout << "[DEBUG] Received " << bytes_received << " bytes from client " << client_id << std::endl;

                std::vector<uint8_t> data(buffer, buffer + bytes_received);
                std::string message = parseWebSocketFrame(data);

                if (!message.empty() && message_callback_) {
                    std::cout << "[DEBUG] Parsed message: " << message << std::endl;
                    message_callback_(client_id, message);
                }
            }

            if (connection_callback_) {
                connection_callback_(client_id, false);
            }
        } else {
            std::cout << "[ERROR] Empty handshake response, closing connection" << std::endl;
        }
    } else {
        std::cout << "[ERROR] Failed to receive handshake, bytes: " << bytes_received
                  << ", error: " << get_socket_error() << std::endl;
    }

    std::cout << "[DEBUG] Closing client " << client_id << " socket" << std::endl;
    close_socket(client_socket);
    
    // Remove from client list
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        client_sockets_.erase(
            std::remove(client_sockets_.begin(), client_sockets_.end(), client_socket),
            client_sockets_.end()
        );
    }
}

std::string NativeWebSocketServer::performWebSocketHandshake(const std::string& request) {
    std::cout << "[DEBUG HANDSHAKE] Starting handshake" << std::endl;

    // Extract WebSocket key
    size_t key_pos = request.find("Sec-WebSocket-Key: ");
    if (key_pos == std::string::npos) {
        std::cout << "[ERROR HANDSHAKE] No Sec-WebSocket-Key found!" << std::endl;
        return "";
    }

    key_pos += 19; // Length of "Sec-WebSocket-Key: "
    size_t key_end = request.find("\r\n", key_pos);
    if (key_end == std::string::npos) {
        std::cout << "[ERROR HANDSHAKE] No \\r\\n after key!" << std::endl;
        return "";
    }

    std::string key = request.substr(key_pos, key_end - key_pos);
    std::cout << "[DEBUG HANDSHAKE] Extracted key: " << key << std::endl;

    // Create accept key using proper WebSocket handshake (RFC 6455)
    // Concatenate key with magic GUID
    std::string magic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::string combined = key + magic;
    std::cout << "[DEBUG HANDSHAKE] Combined: " << combined << std::endl;

    std::string accept_key;

#ifdef _WIN32
    std::cout << "[DEBUG HANDSHAKE] Using Windows Crypto API" << std::endl;
    // Use Windows Crypto API for SHA-1
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    BYTE hash[20];
    DWORD hash_len = 20;

    if (CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        std::cout << "[DEBUG HANDSHAKE] CryptAcquireContext success" << std::endl;
        if (CryptCreateHash(hProv, CALG_SHA1, 0, 0, &hHash)) {
            std::cout << "[DEBUG HANDSHAKE] CryptCreateHash success" << std::endl;
            if (CryptHashData(hHash, (const BYTE*)combined.c_str(), (DWORD)combined.length(), 0)) {
                std::cout << "[DEBUG HANDSHAKE] CryptHashData success" << std::endl;
                if (CryptGetHashParam(hHash, HP_HASHVAL, hash, &hash_len, 0)) {
                    std::cout << "[DEBUG HANDSHAKE] CryptGetHashParam success" << std::endl;
                    // Base64 encode using Windows API
                    DWORD b64_len = 0;
                    CryptBinaryToStringA(hash, hash_len, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, NULL, &b64_len);
                    if (b64_len > 0) {
                        std::cout << "[DEBUG HANDSHAKE] Base64 length: " << b64_len << std::endl;
                        char* b64_str = new char[b64_len];
                        if (CryptBinaryToStringA(hash, hash_len, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, b64_str, &b64_len)) {
                            accept_key = b64_str;  // -1 to remove null terminator
                            std::cout << "[DEBUG HANDSHAKE] Accept key: " << accept_key << std::endl;
                        } else {
                            std::cout << "[ERROR HANDSHAKE] CryptBinaryToStringA failed" << std::endl;
                        }
                        delete[] b64_str;
                    } else {
                        std::cout << "[ERROR HANDSHAKE] Base64 length is 0" << std::endl;
                    }
                } else {
                    std::cout << "[ERROR HANDSHAKE] CryptGetHashParam failed" << std::endl;
                }
            } else {
                std::cout << "[ERROR HANDSHAKE] CryptHashData failed" << std::endl;
            }
            CryptDestroyHash(hHash);
        } else {
            std::cout << "[ERROR HANDSHAKE] CryptCreateHash failed" << std::endl;
        }
        CryptReleaseContext(hProv, 0);
    } else {
        std::cout << "[ERROR HANDSHAKE] CryptAcquireContext failed" << std::endl;
    }
#elif defined(HAVE_BORINGSSL)
    unsigned char hash[20];
    SHA1((const unsigned char*)combined.c_str(), combined.length(), hash);

    // Base64 encode
    BIO* bio = BIO_new(BIO_s_mem());
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    bio = BIO_push(b64, bio);
    BIO_write(bio, hash, 20);
    BIO_flush(bio);

    BUF_MEM* bufferPtr;
    BIO_get_mem_ptr(bio, &bufferPtr);
    accept_key = std::string(bufferPtr->data, bufferPtr->length);
    BIO_free_all(bio);
#else
    #error "No crypto implementation available for WebSocket handshake"
#endif

    if (accept_key.empty()) {
        std::cerr << "[ERROR] Failed to compute WebSocket accept key" << std::endl;
        return "";
    }

    // Create response
    std::ostringstream response;
    response << "HTTP/1.1 101 Switching Protocols\r\n";
    response << "Upgrade: websocket\r\n";
    response << "Connection: Upgrade\r\n";
    response << "Sec-WebSocket-Accept: " << accept_key << "\r\n";
    response << "\r\n";

    return response.str();
}

std::vector<uint8_t> NativeWebSocketServer::createWebSocketFrame(const std::string& message) {
    std::vector<uint8_t> frame;
    
    // Simple text frame (opcode 0x1)
    frame.push_back(0x81); // FIN=1, opcode=1 (text)
    
    size_t len = message.length();
    if (len < 126) {
        frame.push_back((uint8_t)len);
    } else if (len < 65536) {
        frame.push_back(126);
        frame.push_back((uint8_t)(len >> 8));
        frame.push_back((uint8_t)(len & 0xFF));
    } else {
        frame.push_back(127);
        for (int i = 7; i >= 0; i--) {
            frame.push_back((uint8_t)(len >> (i * 8)));
        }
    }
    
    // Add payload
    frame.insert(frame.end(), message.begin(), message.end());
    
    return frame;
}

std::string NativeWebSocketServer::parseWebSocketFrame(const std::vector<uint8_t>& data) {
    if (data.size() < 2) {
        return "";
    }
    
    uint8_t opcode = data[0] & 0x0F;
    if (opcode != 0x1) { // Only handle text frames
        return "";
    }
    
    bool masked = (data[1] & 0x80) != 0;
    uint64_t payload_len = data[1] & 0x7F;
    
    size_t header_len = 2;
    if (payload_len == 126) {
        if (data.size() < 4) return "";
        payload_len = (data[2] << 8) | data[3];
        header_len = 4;
    } else if (payload_len == 127) {
        if (data.size() < 10) return "";
        payload_len = 0;
        for (int i = 0; i < 8; i++) {
            payload_len = (payload_len << 8) | data[2 + i];
        }
        header_len = 10;
    }
    
    if (masked) {
        header_len += 4; // Mask key
    }
    
    if (data.size() < header_len + payload_len) {
        return "";
    }
    
    std::string message;
    if (masked && header_len >= 4) {
        uint8_t mask[4] = {
            data[header_len - 4],
            data[header_len - 3], 
            data[header_len - 2],
            data[header_len - 1]
        };
        
        for (size_t i = 0; i < payload_len; i++) {
            message += (char)(data[header_len + i] ^ mask[i % 4]);
        }
    } else {
        message = std::string(data.begin() + header_len, data.begin() + header_len + payload_len);
    }
    
    return message;
}

} // namespace api

#endif // HAVE_NATIVE_WEBSOCKETS