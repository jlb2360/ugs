#pragma once

#include <cstdint>
#include <iostream>
#include "ugs_protocol.hpp"

namespace ugs {

class UgsModel {
public:
    explicit UgsModel(uint64_t boot_time_us) noexcept
        : boot_time_us_(boot_time_us) {}

    proto::Mode mode() const noexcept { return mode_; }
    uint8_t     submode() const noexcept { return submode_; }
    uint16_t    error_flags() const noexcept { return error_flags_; }

    bool set_mode(proto::Mode new_mode, uint8_t new_submode) noexcept {
        switch (new_mode) {
            case proto::Mode::Initialize:
            case proto::Mode::Standby:
            case proto::Mode::Operate:
            case proto::Mode::Test:
            case proto::Mode::Bit:
            case proto::Mode::Degraded:
                mode_    = new_mode;
                submode_ = new_submode;
                return true;
            default:
                return false;
        }
    } 

    void sync_time(uint64_t host_unix_time_us, uint64_t now_us) noexcept {
        epoch_offset_us_ = static_cast<int64_t>(host_unix_time_us)
                            - static_cast<int64_t>(now_us);
    }

    uint64_t wall_time_us(uint64_t now_us) const noexcept {
       return static_cast<uint64_t>(static_cast<int64_t>(now_us) + epoch_offset_us_);
    }

    uint64_t uptime_ms(uint64_t now_us) const noexcept {
        return (now_us >= boot_time_us_) ? (now_us - boot_time_us_) / 1000 : 0;
    }

private:
    uint64_t    boot_time_us_    = 0;
    int64_t     epoch_offset_us_ = 0;
    proto::Mode mode_            = proto::Mode::Standby;
    uint8_t     submode_         = 0;
    uint16_t    error_flags_     = 0;
};


}

