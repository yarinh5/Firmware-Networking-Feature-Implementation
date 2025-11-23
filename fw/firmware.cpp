// Firmware implementation
#include "firmware.h"
#include <chrono>
#include <thread>
#include <iostream>

namespace nic {

Firmware::Firmware(SimNic& nic) : nic_(nic) {
    nic_.registerFirmwareInterrupt([this]() { this->onInterrupt(); });
    // Enable default features: RX/TX and link
    uint32_t ctrl = nic_.mmioRead(REG_CTRL);
    ctrl |= CTRL_LINK_ENABLE | CTRL_RX_ENABLE | CTRL_TX_ENABLE;
    nic_.mmioWrite(REG_CTRL, ctrl);
}

Firmware::~Firmware() = default;

void Firmware::onInterrupt() {
    const uint32_t intr = nic_.mmioRead(REG_INTR_STATUS);
    if (!intr) {
        return;
    }
    if (intr & INTR_LINK_EVENT) {
        handleLinkEvent();
    }
    if (intr & INTR_RX_AVAIL) {
        handleRxAvail();
    }
    // Clear W1C
    nic_.mmioWrite(REG_INTR_STATUS, intr);
}

void Firmware::handleLinkEvent() {
    // Read status and notify SW via mailbox
    const uint32_t st = nic_.mmioRead(REG_STATUS);
    const bool linkUp = (st & STATUS_LINK_UP) != 0;
    (void)linkUp;
    // MB: type=LINK, len=1 if up, flags=0
    if (tryWriteMailbox(MB_TYPE_LINK, linkUp ? 1u : 0u, 0u)) {
        // Optionally raise a diagnostic interrupt bit
        nic_.mmioWrite(REG_INTR_STATUS, 0); // no-op to keep model simple
    }
}

void Firmware::handleRxAvail() {
    // Drain RX and notify SW for each packet (simple mailbox)
    RxPacket pkt;
    while (nic_.hwPopRx(pkt)) {
        uint32_t flags = 0;
        if (pkt.checksumOffloaded) {
            flags |= 1u; // bit0: offloaded
        }
        if (pkt.checksumOk) {
            flags |= 2u; // bit1: checksum OK
        }
        // For demo, pass payload length in len, ports encoded in flags high bits
        // flags: [31:16] srcPort, [15:0] (bit0 offloaded, bit1 ok, plus dstPort not encoded)
        flags |= (static_cast<uint32_t>(pkt.udpSrcPort) << 16);
        const uint32_t len = pkt.payloadLen;
        // Try to write mailbox; if busy, wait briefly
        if (!tryWriteMailbox(MB_TYPE_RX_PACKET, len, flags)) {
            // If mailbox was busy and we failed, we retry once shortly (coalescing)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            (void)tryWriteMailbox(MB_TYPE_RX_PACKET, len, flags);
        }
    }
}

bool Firmware::tryWriteMailbox(uint32_t type, uint32_t len, uint32_t flags) {
    // Doorbell 0 means free; 1 means occupied
    if (nic_.mmioRead(REG_MB_DOORBELL) != 0) {
        return false;
    }
    nic_.mmioWrite(REG_MB_TYPE, type);
    nic_.mmioWrite(REG_MB_LEN, len);
    nic_.mmioWrite(REG_MB_FLAGS, flags);
    nic_.mmioWrite(REG_MB_DOORBELL, 1);
    // Also raise a diagnostic interrupt bit to indicate FW->SW event (optional)
    uint32_t intr = nic_.mmioRead(REG_INTR_STATUS);
    intr |= INTR_FW2SW_MB;
    nic_.mmioWrite(REG_INTR_STATUS, intr);
    return true;
}

} // namespace nic


