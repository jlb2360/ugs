#include "ugs_controller.hpp"
#include "drv_mag.hpp"
#include "drv_udp.hpp"
#include "drv_bme280.hpp"
#include "ugs_codec.hpp"
#include "ugs_protocol.hpp"
#include "ugs_types.hpp"

#include <atomic>
#include <iostream>

namespace{
constexpr uint64_t ENV_SAMPLE_RATE = 1000000; // 1HZ
constexpr uint64_t MAG_SAMPLE_RATE = 20000;
}

namespace ugs {

UgsController::UgsController(UgsModel& model, ViewUdp& view) noexcept
    : model_(model), view_(view) {}

void UgsController::tick(uint64_t now_us) noexcept {
    
    // handle receive
    const size_t rx_len = drv::udp_recv(rx_buf_);
    if (rx_len > 0) {
        handle_rx({rx_buf_.data(), rx_len}, now_us);
    }

    if (model_.mode() != proto::Mode::Standby){
        gather_data(now_us);

        if (model_.mode() == proto::Mode::Operate){
            process_data(now_us);
        }
    }


    handle_tx(now_us);
}

void UgsController::gather_data(uint64_t now_us) noexcept{

    // get the environmental data
    if (now_us - model_.latest_env().timestamp_us >= ENV_SAMPLE_RATE) {
        EnvSample sample_env{};
        if (drv::env_read(sample_env, now_us)){
            model_.update_env(sample_env);
            // stream the data out if we are in a test mode
            if (model_.mode() == proto::Mode::Test && model_.submode() == static_cast<uint8_t>(proto::TestSubMode::StreamEnv)){
                view_.send_env(model_.latest_env(), model_.wall_time_us(now_us));
            }
        } else {
    
            model_.invalidate_env(now_us);

        }
    }

    // get the magnetic data
    if (now_us - model_.latest_env().timestamp_us >= MAG_SAMPLE_RATE) {
        MagSample sample{};
        if (drv::mag_read(sample, now_us)){
            model_.update_mag(sample);

            if (model_.mode() == proto::Mode::Test && 
                (model_.submode() & static_cast<uint8_t>(proto::TestSubMode::StreamMag)) != 0){
                view_.send_mag(model_.latest_mag(), model_.wall_time_us(now_us)); 
            }
        } else {
            model_.invalidate_mag(now_us);
        }
    }


}

void UgsController::process_data(uint64_t now_us) noexcept {
}

void UgsController::handle_tx(uint64_t now_us) noexcept {


    // handle heartbeat
    if (now_us - last_status_us_ >= 1000000) {
        last_status_us_ = now_us;
        view_.send_status(model_, now_us);
    }
}

void UgsController::handle_rx(
    std::span<const uint8_t> rx_data, 
    uint64_t now_us
) noexcept{
    ugs::proto::MsgHeader hdr{};
    const auto res = proto::validate_packet(rx_data, hdr);
    if (res != proto::ParseResult::Ok) {
        std::cerr << "[RX DROP] len=" << rx_data.size()
                  << " ParseResult=" << static_cast<int>(res) 
                  << " magic=0x" << std::hex << hdr.magic << std::dec << "\n";
        return;
    }
    std::cout << "[RX OK] msg_id=0x" << std::hex << static_cast<int>(hdr.msg_id)
              << std::dec << " seq=" << hdr.seq_num << "\n"; 

    switch (hdr.msg_id){
        case ugs::proto::MsgId::CmdSetMode: {
            ugs::proto::CmdSetModePayload cmd{};
            if (ugs::proto::extract_payload(rx_data, hdr, cmd) &&
                model_.set_mode(cmd.mode, cmd.submode)) {
                view_.send_ack(hdr.seq_num, model_.wall_time_us(now_us));
            } else {
                view_.send_invalid(hdr.seq_num, model_.wall_time_us(now_us));
            }
            break;
        }

        case proto::MsgId::CmdSyncTime: {
            proto::CmdSyncTimePayload cmd{};
            if (ugs::proto::extract_payload(rx_data, hdr, cmd)) {
                model_.sync_time(cmd.unix_time_us, now_us);
                view_.send_ack(hdr.seq_num, model_.wall_time_us(now_us));
            } else {
                view_.send_invalid(hdr.seq_num, model_.wall_time_us(now_us));
            }
            break;
        }

        case proto::MsgId::CmdConfigure: {
            proto::CmdConfigurePayload cmd{};
            if (proto::extract_payload(rx_data, hdr, cmd)){
                view_.send_ack(hdr.seq_num, model_.wall_time_us(now_us));
            } else {
                view_.send_invalid(hdr.seq_num, model_.wall_time_us(now_us));
            }
            break;
        }

        default:
            view_.send_invalid(hdr.seq_num, model_.wall_time_us(now_us));
            break;
    }
}


}
