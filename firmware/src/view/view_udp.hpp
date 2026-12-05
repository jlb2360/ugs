#pragma once

#include <array>
#include <cstdint>

#include "ugs_codec.hpp"
#include "ugs_model.hpp"
#include "ugs_protocol.hpp"
#include "ugs_types.hpp"

namespace ugs {

class ViewUdp {
public:

    bool send_status(const UgsModel& model, uint64_t now_us) noexcept;
    bool send_ack(uint16_t acked_seq_num, uint64_t wall_time_us) noexcept;
    bool send_invalid(uint16_t acked_seq_num, uint64_t wall_time_us) noexcept;
    bool send_env(const EnvSample& sample, uint64_t wall_time_us) noexcept;
    bool send_mag(const MagSample& sample, uint64_t wall_time_us) noexcept;

private:
    template <typename PayloadT>
    bool transmit(proto::MsgId msg_id, uint64_t timestamp_us, const PayloadT& payload) noexcept;

    std::array<uint8_t, proto::kMaxPacketSize> tx_buf_{};
    uint16_t                                   tx_seq_ = 0;
};

}
