// Simulated NIC hardware model
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include "nic_regs.h"

namespace nic {

class SimNic {
public:
    SimNic();
    ~SimNic();

    // MMIO register access (32-bit)
    uint32_t mmioRead(uint32_t offset);
    void mmioWrite(uint32_t offset, uint32_t value);

    // Firmware-side API (trusted) to pull RX packets from HW FIFO
    bool hwPopRx(RxPacket& outPacket);

    // Firmware interrupt registration
    void registerFirmwareInterrupt(const std::function<void()>& cb);

    // Utility: compute "offloaded" UDP checksum (simplified)
    static bool computeUdpChecksumOk(const RxPacket& pkt);

private:
    void resetLocked();
    void raiseInterrupt(uint32_t intrBits);
    void handleSwCommand(uint32_t cmd, uint32_t arg0, uint32_t arg1);
    void injectLinkUp();
    void injectRxDemo(const std::string& payload, uint16_t srcPort, uint16_t dstPort);

    static constexpr size_t kRegCount = 64; // 64 * 4 bytes = 256B space
    std::array<std::atomic<uint32_t>, kRegCount> regs_;

    std::function<void()> fwInterrupt_;

    std::mutex rxMutex_;
    std::deque<RxPacket> rxFifo_;
};

} // namespace nic


