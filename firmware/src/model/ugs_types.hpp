#pragma once
#include <cstdint>
#include <span>
#include <array>

#include "ugs_protocol.hpp"


// These structures are all for the communication between controller, view, and model

namespace ugs {
    
   struct EnvSample {
        uint64_t timestamp_us   = 0;
        float    temp_c         = 0.0f;
        float    pressure_hpa   = 0.0f;
        float    humidity_rh    = 0.0f;
        bool     valid          = false;
    };

    struct MagSample {
        uint64_t timestamp_us   = 0;
        float    x_ut           = 0.0f;
        float    y_ut           = 0.0f;
        float    z_ut           = 0.0f;
        bool     valid          = false;
    };

    struct AudioIqView {
        uint64_t timestamp_us   = 0;
        uint32_t sample_rate_hz = 0;
        std::span<const int16_t> audio_samples{}; // real-valued audio
        bool     valid          = false;
    };

    struct DetectionEvent {
        uint64_t timestamp_us   = 0;
        uint32_t event_id       = 0;
        uint8_t  confidence     = 0;
        float    acoustic_rms   = 0;
        float    peak_freq_hz   = 0;
        float    mag_delta_ut   = 0;
        bool     valid          = false;
        EnvSample env{};
    }; 

}
