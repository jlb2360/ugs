#include "drv_udp.hpp"

#include <cstring>
#include <WinSock2.h>
#include <WS2tcpip.h>

namespace ugs::drv {

namespace {
SOCKET      g_sock_fd         = INVALID_SOCKET;
bool        g_wsa_initialized = false;
sockaddr_in g_remote_addr     = {};
} // namespace

bool udp_init(
    uint16_t local_port, 
    const char *remote_ip, 
    uint16_t remote_port
) noexcept {
    
    if (g_sock_fd != INVALID_SOCKET || g_wsa_initialized) {
        udp_deinit();
    }

    WSADATA wsa_data{};
    if (::WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        return false;
    }
    g_wsa_initialized = true;

    g_sock_fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_sock_fd == INVALID_SOCKET){
        udp_deinit();
        return false;
    }


    BOOL opt = TRUE;
    ::setsockopt(
        g_sock_fd, 
        SOL_SOCKET, 
        SO_REUSEADDR, 
        reinterpret_cast<const char*>(&opt), 
        sizeof(opt)
    );

    // Set non-blocking
    u_long mode = 1;
    if (::ioctlsocket(g_sock_fd, FIONBIO, &mode) != 0) {
        udp_deinit();
        return false;
    }

    sockaddr_in local_addr{};
    local_addr.sin_family       = AF_INET;
    local_addr.sin_addr.s_addr  = htonl(INADDR_ANY);
    local_addr.sin_port         = htons(local_port);

    if (::bind(g_sock_fd, reinterpret_cast<const sockaddr*>(&local_addr), sizeof(local_addr)) == SOCKET_ERROR) {
        udp_deinit();
        return false;
    }


    std::memset(&g_remote_addr, 0, sizeof(g_remote_addr));
    g_remote_addr.sin_family = AF_INET;
    g_remote_addr.sin_port   = htons(remote_port);

    if (::inet_pton(AF_INET, remote_ip, &g_remote_addr.sin_addr) != 1) {
        udp_deinit();
        return false;
    }

    return true;
}

void udp_deinit() noexcept{
    if (g_sock_fd != INVALID_SOCKET) {
        ::closesocket(g_sock_fd);
        g_sock_fd = INVALID_SOCKET;
    }

    if (g_wsa_initialized) {
        ::WSACleanup();
        g_wsa_initialized = false;
    }
}


bool udp_send(std::span<const uint8_t> data) noexcept {

    if (g_sock_fd == INVALID_SOCKET || data.empty()) {
        return false;
    }

    int sent = ::sendto(
        g_sock_fd, 
        reinterpret_cast<const char*>(data.data()), 
        static_cast<int>(data.size()), 
        0, 
        reinterpret_cast<const sockaddr*>(&g_remote_addr), 
        sizeof(g_remote_addr));


    return sent == static_cast<int>(data.size());
}

size_t udp_recv(std::span<uint8_t> rx_buf) noexcept {

    if (g_sock_fd == INVALID_SOCKET || rx_buf.empty()) {
        return 0;
    }

    int n = ::recvfrom(
        g_sock_fd, 
        reinterpret_cast<char*>(rx_buf.data()), 
        static_cast<int>(rx_buf.size()), 
        0, nullptr, nullptr);

    if (n == SOCKET_ERROR) {
        // WSAEWOULDBLOCK simply means no packet has arrived yet
        return 0;
    }

    return static_cast<size_t>(n);
}

}




