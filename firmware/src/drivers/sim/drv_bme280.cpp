#include "drv_bme280.hpp"

#include <cmath>

namespace ugs::drv{

namespace{
bool g_initialized = false;
}

bool env_init() noexcept {
    g_initialized = true;
    return true;
}

bool env_read(EnvSample& out, uint64_t now_us) noexcept {
    if (!g_initialized) {
        return false;
    }

    const float t_sec = static_cast<float>(now_us) * 1e-6f;

    out.timestamp_us    = now_us;
    out.temp_c          = 22.5f + 0.5f * std::sin(t_sec * 0.2f);
    out.pressure_hpa    = 1013.25f + 0.15f * std::cos(t_sec * 0.1f);
    out.humidity_rh     = 48.0f + 1.5f * std::sin(t_sec * 0.15f);
    return true;
}

}
