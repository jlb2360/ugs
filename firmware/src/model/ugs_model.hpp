#pragma once

#include <cstdint>
#include <iostream>
#include "ugs_protocol.hpp"
#include "ugs_types.hpp"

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

    const EnvSample& latest_env() const noexcept { return latest_env_; }

    void update_env(const EnvSample& sample) noexcept {
        latest_env_ = sample;
        latest_env_.valid = true;
    }

    void invalidate_env(uint64_t now_us) noexcept {
        latest_env_.timestamp_us = now_us;
        latest_env_.valid = false;
    }

    const MagSample& latest_mag() const noexcept { return latest_mag_; }

    void update_mag(const MagSample& sample) noexcept {
        latest_mag_ = sample;
        latest_mag_.valid = true;
    }

    void invalidate_mag(uint64_t now_us) noexcept {
        latest_env_.timestamp_us = now_us;
        latest_mag_.valid = false;
    }

    // needs to be added
    // The detection will be filled by the process_data
    void process_data(DetectionEvent *det) noexcept;


private:
    uint64_t    boot_time_us_    = 0;
    int64_t     epoch_offset_us_ = 0;
    proto::Mode mode_            = proto::Mode::Standby;
    uint8_t     submode_         = 0;
    uint16_t    error_flags_     = 0;

    // data to be filled from a driver
    EnvSample latest_env_{};    
    MagSample latest_mag_{};
    AudioIqView latest_audio_{};

    // data for the audio processing
    float lta_ = 0.0f;
    float sta_ = 0.0f;

    // audio processing configurable paramaters
    float alpha_s = 0.00125; // 50 ms with 16 kHz
    float alpha_l = 0.00003125; // 2.0 s with 16 kHz
    float warmup_time = 0.5; // let LTA find the noise floor over 0.5 s

};


}

