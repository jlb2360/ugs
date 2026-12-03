#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace ugs::drv {

bool udp_init(uint16_t local_part, const char* remote_ip, uint16_t remote_port) noexcept;

void udp_deinit() noexcept;

bool udp_send(std::span<const uint8_t> data) noexcept;

size_t udp_recv(std::span<uint8_t> rx_buf) noexcept;

}
