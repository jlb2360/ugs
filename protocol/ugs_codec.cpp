#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

#include "ugs_protocol.hpp"


namespace ugs::proto{

constexpr uint16_t kMagic           = 0x5547;
constexpr uint8_t  kProtocolVersion = 1;
constexpr size_t   kMinPacketSize   = sizeof(MsgHeader) + sizeof(MsgFooter);
constexpr size_t   kMaxPacketSize   = sizeof(MsgHeader) + sizeof(StreamAudioIqPayload) + sizeof(MsgFooter);

enum class ParseResult : uint8_t {
    Ok = 0,
    TooShort,
    BadMagic,
    BadVersion,
    LengthMismatch,
    BadCrc,
};

// =============================================================================
// CRC16-CCITT-FALSE (Poly: 0x1021, Init: 0xFFFF, No reflection, No final XOR)
// =============================================================================
constexpr uint16_t crc16_ccitt(std::span<const uint8_t> data) noexcept {
    uint16_t crc = 0xFFFF;
    for (uint8_t byte : data) {
        crc ^= static_cast<uint16_t>(byte) << 8;
        for (int i = 0; i < 8; ++i) {
            if (crc & 0x8000) {
                crc = static_cast<uint16_t>((crc << 1) ^ 0x1021);
            } else {
                crc = static_cast<uint16_t>(crc << 1);
            }
        }
    }
    return crc;
}


// =============================================================================
// Packet Serializer
//  Returns total bytes written to `out_buf`, or 0 if `out_buf` is too small.
// =============================================================================
template <typename PayloadT>
size_t serialize_packet(
    std::span<uint8_t>  out_buf,
    MsgId               msg_id,
    uint16_t            seq_num,
    uint64_t            timestamp_us,
    const PayloadT&     payload) noexcept {
    
    static_assert(
        std::is_trivially_copyable_v<PayloadT>, 
        "Wrie payload must be trivially copyable"
    );

    constexpr size_t payload_bytes = std::is_empty_v<PayloadT> ? 0 : sizeof(PayloadT);

}



























}
