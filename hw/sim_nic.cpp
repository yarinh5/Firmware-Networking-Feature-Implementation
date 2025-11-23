// Simulated NIC implementation
#include "sim_nic.h"
#include <chrono>
#include <cstring>
#include <iostream>

namespace nic {

SimNic::SimNic() {
    for (auto& r : regs_) {
        r.store(0);
    }
    resetLocked();
}

SimNic::~SimNic() {
    // nothing persistent
}

void SimNic::resetLocked() {
    for (auto& r : regs_) {
        r.store(0);
    }
    regs_[REG_INTR_MASK / 4].store(INTR_LINK_EVENT | INTR_RX_AVAIL | INTR_FW2SW_MB);
    regs_[REG_STATUS / 4].store(0);
    {
        std::lock_guard<std::mutex> lock(rxMutex_);
        rxFifo_.clear();
    }
}

uint32_t SimNic::mmioRead(uint32_t offset) {
    const uint32_t idx = (offset >> 2);
    if (idx >= kRegCount) {
        return 0;
    }
    return regs_[idx].load();
}

void SimNic::mmioWrite(uint32_t offset, uint32_t value) {
    const uint32_t idx = (offset >> 2);
    if (idx >= kRegCount) {
        return;
    }

    if (offset == REG_CTRL) {
        if (value & CTRL_RESET) {
            resetLocked();
        }
        regs_[idx].store(value & ~CTRL_RESET);
        return;
    }

    if (offset == REG_INTR_STATUS) {
        // W1C
        const uint32_t oldv = regs_[idx].load();
        regs_[idx].store(oldv & ~value);
        return;
    }

    if (offset == REG_SW_CMD) {
        // Consume args immediately
        const uint32_t arg0 = regs_[REG_SW_ARG0 / 4].load();
        const uint32_t arg1 = regs_[REG_SW_ARG1 / 4].load();
        regs_[idx].store(value);
        handleSwCommand(value, arg0, arg1);
        return;
    }

    regs_[idx].store(value);
}

bool SimNic::hwPopRx(RxPacket& outPacket) {
    std::lock_guard<std::mutex> lock(rxMutex_);
    if (rxFifo_.empty()) {
        return false;
    }
    outPacket = std::move(rxFifo_.front());
    rxFifo_.pop_front();
    return true;
}

void SimNic::registerFirmwareInterrupt(const std::function<void()>& cb) {
    fwInterrupt_ = cb;
}

void SimNic::raiseInterrupt(uint32_t intrBits) {
    const uint32_t mask = regs_[REG_INTR_MASK / 4].load();
    const uint32_t newBits = intrBits & mask;
    if (!newBits) {
        return;
    }
    const uint32_t cur = regs_[REG_INTR_STATUS / 4].load();
    regs_[REG_INTR_STATUS / 4].store(cur | newBits);
    if (fwInterrupt_) {
        fwInterrupt_(); // call synchronously for the simulation
    }
}

void SimNic::handleSwCommand(uint32_t cmd, uint32_t arg0, uint32_t arg1) {
    switch (cmd) {
        case SW_CMD_INJECT_LINK_UP:
            injectLinkUp();
            break;
        case SW_CMD_INJECT_RX: {
            // arg0: payload length hint (ignored), arg1: dst port (low 16) | src port (high 16)
            const uint16_t dst = static_cast<uint16_t>(arg1 & 0xFFFF);
            const uint16_t src = static_cast<uint16_t>((arg1 >> 16) & 0xFFFF);
            std::string payload = "Hello from HW (UDP)";
            if (arg0 > 0 && arg0 < 4096) {
                payload.resize(static_cast<size_t>(arg0), 'A');
            }
            injectRxDemo(payload, src, dst);
            break;
        }
        default:
            break;
    }
}

void SimNic::injectLinkUp() {
    // Set status bit
    const uint32_t st = regs_[REG_STATUS / 4].load();
    regs_[REG_STATUS / 4].store(st | STATUS_LINK_UP);
    raiseInterrupt(INTR_LINK_EVENT);
}

bool SimNic::computeUdpChecksumOk(const RxPacket& pkt) {
    // Simplified "checksum": sum of bytes modulo 256 equals 0 means OK
    uint32_t sum = 0;
    for (char c : pkt.payload) {
        sum += static_cast<unsigned char>(c);
    }
    sum += (pkt.udpDstPort & 0xFF) + (pkt.udpDstPort >> 8);
    sum += (pkt.udpSrcPort & 0xFF) + (pkt.udpSrcPort >> 8);
    return (sum & 0xFF) == 0;
}

void SimNic::injectRxDemo(const std::string& payload, uint16_t srcPort, uint16_t dstPort) {
    RxPacket pkt;
    pkt.payload = payload;
    pkt.payloadLen = static_cast<uint32_t>(payload.size());
    pkt.udpSrcPort = srcPort;
    pkt.udpDstPort = dstPort;
    const uint32_t feat = regs_[REG_FEATURE_EN / 4].load();
    pkt.checksumOffloaded = (feat & FEAT_CSUM_OFFLOAD) != 0;
    if (pkt.checksumOffloaded) {
        pkt.checksumOk = computeUdpChecksumOk(pkt);
    } else {
        pkt.checksumOk = false; // not computed by HW
    }
    {
        std::lock_guard<std::mutex> lock(rxMutex_);
        rxFifo_.push_back(std::move(pkt));
    }
    // Only signal if RX is enabled
    const uint32_t ctrl = regs_[REG_CTRL / 4].load();
    if (ctrl & CTRL_RX_ENABLE) {
        raiseInterrupt(INTR_RX_AVAIL);
    }
}

} // namespace nic


