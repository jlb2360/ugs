#pragma once
#include <cstdint>
#include <span>
#include <array>

#include "ugs_protocol.hpp"


// These structures are all for the communication between controller, view, and model

namespace ugs {
    
   struct EnvSample {
        uint64_t timestamp_us = 0;
        float    temp_c = 0.0f;
        float    pressure_hpa = 0.0f;
        float    humidity_rh = 0.0f;
        bool     valid = false;
    };

    struct MagSample {
        uint64_t timestamp_us = 0;
        float    x_ut = 0.0f;
        float    y_ut = 0.0f;
        float    z_ut = 0.0f;
        bool     valid = false;
    };

    struct AudioIqView {
        uint64_t timestamp_us   = 0;
        uint32_t sample_rate_hz = 0;
        std::span<const int16_t> iq_data{}; // Interleaved: I0, Q0, I1, Q1... (2 * num_pairs)
        bool     valid          = false;
    };

    struct DetectionEvent {
        uint64_t timestamp_us;
        uint32_t event_id;
        uint8_t  confidence;
        float    acoustic_rms;
        float    peak_freq_hz;
        float    mag_delta_ut;
        EnvSample env;
    }; 

}
