// Firmware model that runs "on device" and handles NIC interrupts
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include "nic_regs.h"
#include "sim_nic.h"

namespace nic {

class Firmware {
public:
    explicit Firmware(SimNic& nic);
    ~Firmware();

    // No copy
    Firmware(const Firmware&) = delete;
    Firmware& operator=(const Firmware&) = delete;

private:
    void onInterrupt();
    void handleLinkEvent();
    void handleRxAvail();
    bool tryWriteMailbox(uint32_t type, uint32_t len, uint32_t flags);

    SimNic& nic_;
};

} // namespace nic


