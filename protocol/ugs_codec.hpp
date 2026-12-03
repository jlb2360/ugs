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
    constexpr size_t total_bytes   = sizeof(MsgHeader) + payload_bytes + sizeof(MsgFooter);

    if (out_buf.size() < total_bytes){
        return 0;
    }

    MsgHeader hdr{};
    hdr.magic       = kMagic;
    hdr.version     = kProtocolVersion;
    hdr.msg_id      = msg_id;
    hdr.seq_num     = seq_num;
    hdr.payload_len = static_cast<uint16_t>(payload_bytes);
    hdr.timestamp_us= timestamp_us;

    std::memcpy(out_buf.data(), &hdr, sizeof(MsgHeader));

    if constexpr (payload_bytes > 0){
        std::memcpy(out_buf.data() + sizeof(MsgHeader), &payload, payload_bytes);
    }

    constexpr size_t crc_region_len = sizeof(MsgHeader) + payload_bytes;
    MsgFooter ftr{};
    ftr.crc16   = crc16_ccitt(out_buf.first(crc_region_len));
    ftr.reserved = 0;

    std::memcpy(out_buf.data() + crc_region_len, &ftr, sizeof(MsgFooter));
    return total_bytes;
}


// =============================================================================
// Two-Step Deserializer (Validate frame first, then extract typed payload)
// =============================================================================
inline ParseResult validate_packet(
    std::span<const uint8_t> rx_buf,
    MsgHeader&               out_hdr
) noexcept {
    
    if (rx_buf.size() < kMinPacketSize) {
        return ParseResult::TooShort;
    }

    std::memcpy(&out_hdr, rx_buf.data(), sizeof(MsgHeader));

    if (out_hdr.magic != kMagic){
        return ParseResult::BadMagic;
    }

    if (out_hdr.version != kProtocolVersion){
        return ParseResult::BadVersion;
    }

    const size_t expected_size = sizeof(MsgHeader) + out_hdr.payload_len + sizeof(MsgFooter);
    if (rx_buf.size() != expected_size){
        return ParseResult::LengthMismatch;
    }

    const size_t crc_region_len = sizeof(MsgHeader) + out_hdr.payload_len;
    MsgFooter ftr{};
    std::memcpy(&ftr, rx_buf.data() + crc_region_len, sizeof(MsgFooter));

    const uint16_t computed_crc = crc16_ccitt(rx_buf.first(crc_region_len));
    if (computed_crc != ftr.crc16) {
        return ParseResult::BadCrc;
    }

    return ParseResult::Ok;

}


template<typename PayloadT>
bool extract_payload(
    std::span<const uint8_t> rx_buf,
    const MsgHeader&         hdr,
    PayloadT&                out_payload
) noexcept {
    static_assert(
        std::is_trivially_copyable_v<PayloadT>, 
        "Wire payload must be trivially copyable"
    );

    if (hdr.payload_len != sizeof(PayloadT)){
        return false;
    }

    std::memcpy(&out_payload, rx_buf.data() + sizeof(MsgHeader), sizeof(PayloadT));
    return true;
}






















}
