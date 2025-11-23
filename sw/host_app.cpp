// Host-side demo application
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>
#include "nic_regs.h"
#include "sim_nic.h"
#include "firmware.h"

using namespace nic;

static void waitForMailboxAndDump(SimNic& nic, int timeoutMs) {
    const auto start = std::chrono::steady_clock::now();
    while (true) {
        if (nic.mmioRead(REG_MB_DOORBELL) != 0) {
            const uint32_t type = nic.mmioRead(REG_MB_TYPE);
            const uint32_t len = nic.mmioRead(REG_MB_LEN);
            const uint32_t flags = nic.mmioRead(REG_MB_FLAGS);
            // Ack
            nic.mmioWrite(REG_MB_DOORBELL, 0);
            switch (type) {
                case MB_TYPE_LINK: {
                    std::cout << "[SW] Mailbox: LINK event -> " << (len ? "UP" : "DOWN") << "\n";
                    break;
                }
                case MB_TYPE_RX_PACKET: {
                    const bool offloaded = (flags & 1u) != 0;
                    const bool csumOk = (flags & 2u) != 0;
                    const uint16_t srcPort = static_cast<uint16_t>((flags >> 16) & 0xFFFF);
                    std::cout << "[SW] Mailbox: RX packet len=" << len
                              << " srcPort=" << srcPort
                              << " offloaded=" << (offloaded ? "yes" : "no")
                              << " csumOk=" << (csumOk ? "yes" : "no") << "\n";
                    break;
                }
                default:
                    std::cout << "[SW] Mailbox: unknown type=" << type << "\n";
                    break;
            }
            return;
        }
        const auto now = std::chrono::steady_clock::now();
        const int elapsed = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count());
        if (elapsed > timeoutMs) {
            std::cout << "[SW] Timeout waiting for mailbox\n";
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

int main() {
    std::cout << "=== Firmware Networking Feature Demo ===\n";
    SimNic hw;
    Firmware fw(hw);

    // Configure features: enable checksum offload and QoS (stub)
    uint32_t feats = hw.mmioRead(REG_FEATURE_EN);
    feats |= FEAT_CSUM_OFFLOAD | FEAT_QOS_ENABLE;
    hw.mmioWrite(REG_FEATURE_EN, feats);
    hw.mmioWrite(REG_QOS_CFG, 0x1); // queue1 high prio (stub)
    std::cout << "[SW] Enabled features: checksum offload + QoS(stub)\n";

    // Inject a LINK UP event
    std::cout << "[SW] Injecting LINK UP event...\n";
    hw.mmioWrite(REG_SW_CMD, SW_CMD_INJECT_LINK_UP);
    waitForMailboxAndDump(hw, 1000);

    // Inject an RX packet
    std::cout << "[SW] Injecting RX packet (UDP)...\n";
    hw.mmioWrite(REG_SW_ARG0, 32); // payload length hint
    hw.mmioWrite(REG_SW_ARG1, (12345u << 16) | 8080u); // src=12345, dst=8080
    hw.mmioWrite(REG_SW_CMD, SW_CMD_INJECT_RX);
    waitForMailboxAndDump(hw, 1000);

    std::cout << "Demo complete.\n";
    return 0;
}


