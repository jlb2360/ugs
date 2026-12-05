#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <thread>

#include "drv_udp.hpp"
#include "drv_mag.hpp"
#include "drv_bme280.hpp"
#include "ugs_controller.hpp"
#include "ugs_model.hpp"
#include "view_udp.hpp"

// creates a "local" global (i.e links to only main and no other file)
namespace {
std::atomic<bool> g_running{true};

void handle_signal(int) {
    g_running = false;
}

uint64_t now_us() {
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
}

} // namespace

int main() {

    std::signal(SIGINT, handle_signal);

    constexpr uint16_t kLocalPort = 5000;
    constexpr uint16_t kRemotePort = 5001;

    if (!ugs::drv::udp_init(kLocalPort, "127.0.0.1", kRemotePort)){
        std::cerr << "[SIM] Failed to initialize UDP driver on port " << kLocalPort << "\n";
        return 1;
    }

    if (!ugs::drv::env_init()){
        std::cerr << "[SIM] Failed to initialize BME280 driver " << "\n";
        return 1;
    }

    if (!ugs::drv::mag_init()){
        std::cerr << "[SIM] Failed to initialize MAG driver " << "\n";
        return 1;
    }


    ugs::UgsModel       model(now_us());
    ugs::ViewUdp        view;
    ugs::UgsController  controller(model, view);

    std::cout << "[SIM] Running UGS simulator (RX=" << kLocalPort
              << ", TX=127.0.0.1:" << kRemotePort << "). Press Ctrl+C to stop.\n";

    while (g_running) {
        controller.tick(now_us());
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    ugs::drv::udp_deinit();
    std::cout << "[SIM] Shutdown cleanly.\n";
    return 0;   
}
