// Simple register and feature definitions for the simulated NIC
#pragma once

#include <cstdint>
#include <string>

namespace nic {

// MMIO register offsets (byte offsets in a flat u32 register space)
enum : uint32_t {
    REG_CTRL            = 0x00, // control bits
    REG_STATUS          = 0x04, // status bits
    REG_INTR_STATUS     = 0x08, // interrupt status (W1C)
    REG_INTR_MASK       = 0x0C, // interrupt mask (1=enabled)
    REG_FEATURE_EN      = 0x10, // feature enable bits
    REG_QOS_CFG         = 0x14, // simple QoS config (prio bits)

    // Simple mailbox interface FW -> SW (for demo)
    REG_MB_DOORBELL     = 0x20, // set by FW to notify SW
    REG_MB_TYPE         = 0x24, // event type
    REG_MB_LEN          = 0x28, // length/data0
    REG_MB_FLAGS        = 0x2C, // flags/data1

    // SW -> HW control (for demo injections)
    REG_SW_CMD          = 0x40, // command from host SW to HW
    REG_SW_ARG0         = 0x44, // argument
    REG_SW_ARG1         = 0x48, // argument
};

// CTRL bits
enum : uint32_t {
    CTRL_RESET          = 1u << 0,
    CTRL_LINK_ENABLE    = 1u << 1,
    CTRL_RX_ENABLE      = 1u << 2,
    CTRL_TX_ENABLE      = 1u << 3,
};

// STATUS bits
enum : uint32_t {
    STATUS_LINK_UP      = 1u << 0,
};

// INTR bits
enum : uint32_t {
    INTR_LINK_EVENT     = 1u << 0,
    INTR_RX_AVAIL       = 1u << 1,
    INTR_FW2SW_MB       = 1u << 2, // FW wrote mailbox (diagnostic)
};

// FEATURE bits
enum : uint32_t {
    FEAT_CSUM_OFFLOAD   = 1u << 0, // UDP checksum offload
    FEAT_QOS_ENABLE     = 1u << 1, // simple two-queue SP QoS
};

// QOS config (for simplicity)
// bit0: Q1 priority (1 = high priority), bit1: reserved

// Mailbox types (FW -> SW)
enum : uint32_t {
    MB_TYPE_NONE        = 0,
    MB_TYPE_LINK        = 1,
    MB_TYPE_RX_PACKET   = 2,
};

// SW commands (SW -> HW) for demo
enum : uint32_t {
    SW_CMD_NONE         = 0,
    SW_CMD_INJECT_LINK_UP = 1,
    SW_CMD_INJECT_RX      = 2, // inject a demo UDP frame
};

struct RxPacket {
    // Minimal metadata for demo
    bool checksumOffloaded;
    bool checksumOk;
    uint16_t udpDstPort;
    uint16_t udpSrcPort;
    uint32_t payloadLen;
    // For demo, we store payload as a string (ASCII)
    std::string payload;
};

} // namespace nic


