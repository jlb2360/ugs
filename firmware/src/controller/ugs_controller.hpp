#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "ugs_codec.hpp"
#include "ugs_model.hpp"
#include "view_udp.hpp"


namespace ugs {


class UgsController {
public:
    UgsController(UgsModel& model, ViewUdp& view) noexcept;

    void tick(uint64_t now_us) noexcept;

private:
    void handle_rx(std::span<const uint8_t> rx_data, uint64_t now_us) noexcept;
    void gather_data(uint64_t now_us) noexcept;
    void process_data(uint64_t now_us) noexcept;
    void handle_tx(uint64_t now_us) noexcept;

    UgsModel&   model_;
    ViewUdp&    view_;

    std::array<uint8_t, proto::kMaxPacketSize>  rx_buf_{};
    uint64_t                                    last_status_us_ = 0;

};

}
