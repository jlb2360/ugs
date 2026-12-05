#include "view_udp.hpp"
#include "drv_udp.hpp"
#include "ugs_protocol.hpp"

namespace ugs {

template<typename PayloadT>
bool ViewUdp::transmit(proto::MsgId msg_id, uint64_t timestamp_us, const PayloadT& payload) noexcept{
        const size_t len = ugs::proto::serialize_packet(
            tx_buf_, 
            msg_id,
            tx_seq_++, 
            timestamp_us, 
            payload
        );

    if (len == 0) {
        return false;
    }

    return drv::udp_send({tx_buf_.data(), len});
}


bool ViewUdp::send_status(const UgsModel& model, uint64_t now_us) noexcept{
    proto::UGSStatusPayload status {};
    status.uptime_ms = model.uptime_ms(now_us);
    status.mode = model.mode();
    status.submode = model.submode();
    status.error_flags = model.error_flags();

    return transmit(
        proto::MsgId::Status,
        model.wall_time_us(now_us),
        status
    );
}

bool ViewUdp::send_ack(uint16_t acked_seq_num, uint64_t wall_time_us) noexcept{
    proto::AckPayload ack {};
    ack.acked_seq_num = acked_seq_num;
    ack.reserved = 0;

    return transmit(
        proto::MsgId::Ack,
        wall_time_us,
        ack
    );
}

bool ViewUdp::send_invalid(uint16_t acked_seq_num, uint64_t wall_time_us) noexcept{
    proto::InvalidPayload invalid {};
    invalid.acked_seq_num = acked_seq_num;
    invalid.reserved = 0;

    return transmit(
        proto::MsgId::Invalid,
        wall_time_us,
        invalid
    );
}

bool ViewUdp::send_env(const EnvSample& sample, uint64_t wall_time_us) noexcept {
    proto::StreamEnvPayload payload{};
    payload.temp_c       = sample.temp_c;
    payload.pressure_hpa = sample.pressure_hpa;
    payload.humidity_rh  = sample.humidity_rh;

    return transmit(proto::MsgId::StreamEnv, wall_time_us, payload);
}


bool ViewUdp::send_mag(const MagSample& sample, uint64_t wall_time_us) noexcept {
    proto::StreamMagPayload payload{};
    payload.x_ut = sample.x_ut;
    payload.y_ut = sample.y_ut;
    payload.z_ut = sample.z_ut;

    return transmit(proto::MsgId::StreamMag, wall_time_us, payload);
}

}
