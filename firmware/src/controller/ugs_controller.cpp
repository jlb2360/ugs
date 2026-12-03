#include "ugs_controller.hpp"
#include "drv_udp.hpp"
#include "ugs_codec.hpp"
#include "ugs_protocol.hpp"

#include <iostream>

namespace ugs {

UgsController::UgsController(UgsModel& model, ViewUdp& view) noexcept
    : model_(model), view_(view) {}

void UgsController::tick(uint64_t now_us) noexcept {
    
    const size_t rx_len = drv::udp_recv(rx_buf_);
    if (rx_len > 0) {
        handle_rx({rx_buf_.data(), rx_len}, now_us);
    }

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
