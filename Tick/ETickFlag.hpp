#pragma once
#include <cstdint> // For uint32_t

/**
 * @brief Enum class representing tick flags, compatible with MQL5 MqlTick flags.
 * These flags use bitmask values to indicate which tick fields have changed.
 * Compatible with MQL5's use of the `flags` field in the `MqlTick` struct.
 */
enum class ETickFlag : uint32_t // Use uint32_t to match MQL5's uint and allow bitmask operations
{
    TICK_FLAG_NONE   = 0,        // No specific flag set (custom addition for clarity)
    TICK_FLAG_BID    = 1,        // 00000001 - tick has changed the Bid price
    TICK_FLAG_ASK    = 2,        // 00000010 - tick has changed the Ask price
    TICK_FLAG_LAST   = 4,        // 00000100 - tick has changed the last deal price
    TICK_FLAG_VOLUME = 8,        // 00001000 - tick has changed the volume
    TICK_FLAG_BUY    = 16,       // 00010000 - tick is a result of a buy deal
    TICK_FLAG_SELL   = 32        // 00100000 - tick is a result of a sell deal
    // Note: MQL5 might have more flags defined in its documentation.
    // Add them here if needed, ensuring correct bitmask values (64, 128, etc.).
};

// Optional: Helper functions for bitmask operations (outside the enum class)
// These can make it easier to check flags in a TickData.flags field.
// Example:
// bool isBidChanged(uint32_t flags) {
//     return (flags & static_cast<uint32_t>(ETickFlag::TICK_FLAG_BID)) != 0;
// }
// bool isAskChanged(uint32_t flags) {
//     return (flags & static_cast<uint32_t>(ETickFlag::TICK_FLAG_ASK)) != 0;
// }
// uint32_t combineFlags(ETickFlag f1, ETickFlag f2) {
//     return static_cast<uint32_t>(f1) | static_cast<uint32_t>(f2);
// }