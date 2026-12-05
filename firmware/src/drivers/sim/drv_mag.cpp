#include "drv_mag.hpp"

#include <cmath>

namespace ugs::drv {

namespace {
bool g_initialized = false;
} // namespace

bool mag_init() noexcept {
    g_initialized = true;
    return true;
}

bool mag_read(MagSample& out, uint64_t now_us) noexcept {
    if (!g_initialized) {
        return false;
    }

    const float t_sec = static_cast<float>(now_us) * 1e-6f;

    // Mid-latitude Earth magnetic field baseline (~48 uT total) + minor drift
    float x = 22.0f + 0.08f * std::sin(t_sec * 1.3f);
    float y = -2.0f + 0.08f * std::cos(t_sec * 1.7f);
    float z = 43.0f + 0.05f * std::sin(t_sec * 0.9f);

    // Simulated ferrous target passing every 15 seconds (2-second Gaussian pulse)
    const float cycle_t = std::fmod(t_sec, 15.0f) - 7.5f;
    const float anomaly = 8.5f * std::exp(-(cycle_t * cycle_t) / 0.5f);

    x += anomaly;
    y -= 0.4f * anomaly;
    z += 0.6f * anomaly;

    out.timestamp_us = now_us;
    out.x_ut         = x;
    out.y_ut         = y;
    out.z_ut         = z;
    out.valid        = true;
    return true;
}

} // namespace ugs::drv
