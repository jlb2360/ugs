cmake_minimum_required(VERSION 3.20)
project(ugs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Automatically generates compile_commands.json for clangd / Neovim
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# ==============================================================================
# 1. Shared Protocol (Header-Only)
# ==============================================================================
add_library(ugs_protocol INTERFACE)
target_include_directories(ugs_protocol INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol
)

# ==============================================================================
# 2. Shared MVC Core (Hardware-Agnostic)
# ==============================================================================
add_library(ugs_core STATIC
    firmware/src/controller/ugs_controller.cpp
    firmware/src/view/view_udp.cpp
)

target_include_directories(ugs_core PUBLIC
    firmware/src/model
    firmware/src/controller
    firmware/src/view
    firmware/src/drivers/include
)

target_link_libraries(ugs_core PUBLIC ugs_protocol)

target_compile_options(ugs_core PRIVATE
    -Wall -Wextra -Wpedantic
)

# ==============================================================================
# 3. PC Simulator Executable
# ==============================================================================
option(UGS_BUILD_SIM "Build the PC simulator" ON)

if(UGS_BUILD_SIM)
    add_executable(ugs_sim
        firmware/sim/main.cpp
        firmware/src/drivers/sim/drv_udp.cpp
        firmware/src/drivers/sim/drv_bme280.cpp
        firmware/src/drivers/sim/drv_mag.cpp
    )

    target_link_libraries(ugs_sim PRIVATE ugs_core)

    target_compile_options(ugs_sim PRIVATE
        -Wall -Wextra -Wpedantic -g -O0
    )

    if(WIN32)
        target_link_libraries(ugs_sim PRIVATE ws2_32)
    else()
        find_package(Threads REQUIRED)
        target_link_libraries(ugs_sim PRIVATE Threads::Threads)
    endif()
endif()
