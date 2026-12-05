#pragma once

#include <cstdint>
#include "ugs_types.hpp"

namespace ugs::drv {

bool env_init() noexcept;
bool env_read(EnvSample& out, uint64_t now_us) noexcept;

}
