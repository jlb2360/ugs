#pragma once

#include <cstdint>
#include "ugs_types.hpp"

namespace ugs::drv {

bool mag_init() noexcept;
bool mag_read(MagSample& out, uint64_t now_us) noexcept;

}
