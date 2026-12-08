#include "drv_udp.hpp"

#ifdef _WIN32
    #include <cstring>
    #include <WinSock2.h>
    #include <WS2tcpip.h>
    using SocketHandle = SOCKET;
    constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
    using SocketHandle = int;
    constexpr SocketHandle kInvalidSocket = -1;
#endif

namespace ugs::drv {

namespace {
SocketHandle      g_sock         = kInvalidSocket;
sockaddr_in g_remote_addr     = {};

void close_socket(SocketHandle s) noexcept {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

bool set_nonblocking(SocketHandle s) noexcept{
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    const int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}


} // namespace

bool udp_init(
    uint16_t local_port, 
    const char *remote_ip, 
    uint16_t remote_port
) noexcept {
    
    if (g_sock != kInvalidSocket) {
        udp_deinit();
    }

#ifdef _WIN32
    WSADATA wsa_data{};
    if (::WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        return false;
    }
#endif

    g_sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_sock == kInvalidSocket){
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    // Allow rapid restart on Linux without "Address already in use"
    int reuse = 1;
    setsockopt(g_sock, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    if (!set_nonblocking(g_sock)) {
        udp_deinit();
        return false;
    }

    sockaddr_in local_addr{};
    local_addr.sin_family      = AF_INET;
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    local_addr.sin_port        = htons(local_port);

    if (bind(g_sock, reinterpret_cast<const sockaddr*>(&local_addr), sizeof(local_addr)) != 0) {
        udp_deinit();
        return false;
    }

    g_remote_addr            = {};
    g_remote_addr.sin_family = AF_INET;
    g_remote_addr.sin_port   = htons(remote_port);
    if (inet_pton(AF_INET, remote_ip, &g_remote_addr.sin_addr) != 1) {
        udp_deinit();
        return false;
    }

    return true;
}
    
void udp_deinit() noexcept{
    if (g_sock != kInvalidSocket) {
        close_socket(g_sock);
        g_sock = kInvalidSocket;
    }
#ifdef _WIN32
    WSACleanup();
#endif
}


bool udp_send(std::span<const uint8_t> data) noexcept {

    if (g_sock == kInvalidSocket || data.empty()) {
        return false;
    }

#ifdef _WIN32
    int sent = ::sendto(
        g_sock_fd, 
        reinterpret_cast<const char*>(data.data()), 
        static_cast<int>(data.size()), 
        0, 
        reinterpret_cast<const sockaddr*>(&g_remote_addr), 
        static_cast<int>(sizeof(g_remote_addr)));
#else
    const ssize_t sent = sendto(
        g_sock,
        data.data(),
        data.size(),
        0,
        reinterpret_cast<const sockaddr*>(&g_remote_addr),
        sizeof(g_remote_addr));
#endif
        


    return sent == static_cast<decltype(sent)>(data.size());
}

size_t udp_recv(std::span<uint8_t> rx_buf) noexcept {
    if (g_sock == kInvalidSocket || rx_buf.empty()) {
        return 0;
    }

    sockaddr_in sender_addr{};
#ifdef _WIN32
    int sender_len = static_cast<int>(sizeof(sender_addr));
    const int received = recvfrom(
        g_sock,
        reinterpret_cast<char*>(rx_buf.data()),
        static_cast<int>(rx_buf.size()),
        0,
        reinterpret_cast<sockaddr*>(&sender_addr),
        &sender_len);
#else
    socklen_t sender_len = sizeof(sender_addr);
    const ssize_t received = recvfrom(
        g_sock,
        rx_buf.data(),
        rx_buf.size(),
        0,
        reinterpret_cast<sockaddr*>(&sender_addr),
        &sender_len);
#endif

    return (received > 0) ? static_cast<size_t>(received) : 0;
}

}




