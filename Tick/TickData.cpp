
// TickData.cpp
#include "TickData.hpp"
#include <sstream> // For toString()
#include <iomanip> // For std::fixed, std::setprecision
#include <cmath>   // For std::isnan, std::isinf (if needed for stricter validation)
#include <chrono>  // For timestamp validation (optional, might be overkill)

// --- Static Validator Method ---

bool TickData::isValid(const TickData& tick) {
    // 1. Check for NaN or Inf values (optional but good practice)
    // Note: This adds computational overhead. Profile if performance is critical.
    // if (std::isnan(tick.bid) || std::isinf(tick.bid) ||
    //     std::isnan(tick.ask) || std::isinf(tick.ask) ||
    //     std::isnan(tick.last) || std::isinf(tick.last) ||
    //     std::isnan(tick.volume_real) || std::isinf(tick.volume_real)) {
    //     return false;
    // }

    // 2. Basic numerical sanity checks
    if (tick.bid <= 0.0 || tick.ask <= 0.0) {
        return false; // Negative or zero prices are invalid
    }
    if (tick.ask < tick.bid) {
        // Negative spread is generally invalid, though rare arbitrage situations might exist.
        // The framework/user should decide the policy.
        return false;
    }
    if (tick.volume < 0 || tick.volume_real < 0.0) {
        return false; // Negative volumes are invalid
    }

    // 3. Timestamp checks (heuristic)
    // A simple check: timestamp should be after a certain date (e.g., year 2000)
    // and not excessively far in the future (e.g., more than 1 day ahead).
    // This is tricky because clocks can drift, leap seconds, etc.
    // Using a very broad range for now.
    const int64_t MIN_REASONABLE_TIMESTAMP_MS = 946684800000LL; // Jan 1, 2000 00:00:00 UTC in ms
    const int64_t MAX_FUTURE_DRIFT_MS = 86400000LL; // 1 day in ms
    auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::system_clock::now().time_since_epoch())
                      .count();
    if (tick.time < MIN_REASONABLE_TIMESTAMP_MS ||
        tick.time > (now_ms + MAX_FUTURE_DRIFT_MS)) {
        return false; // Timestamp seems unreasonable
    }

    // 4. Microsecond timestamp check (should be consistent with millisecond)
    // Basic check: microsecond part should be within 0-999 relative to millisecond
    int64_t ms_part_from_mcs = tick.time_msc / 1000;
    int64_t us_remainder = tick.time_msc % 1000;
    if (ms_part_from_mcs != tick.time) {
         // This implies a major inconsistency between ms and mcs timestamps.
         // Decide policy: warn, reject, or accept?
         // For strict validation, reject.
         return false;
    }
    if (us_remainder < 0 || us_remainder > 999) {
        // Microsecond part is out of range
        return false;
    }

    // 5. Flags check (optional, depends on MQL5 definition)
    // MQL5 doesn't define invalid flag combinations clearly.
    // We can pass this for now, or define a set of "known bad" flags if needed.
    // For example, if a specific flag means "corrupted data", check for it.

    // If all checks pass
    return true;
}

// --- Constructor ---

TickData::TickData(
    int64_t t, double b, double a, double l,
    int64_t vol, int64_t t_msc, uint32_t f,
    double vol_r, bool validate)
    : time(t), bid(b), ask(a), last(l), volume(vol),
      time_msc(t_msc), flags(f), volume_real(vol_r),
      valid(0), padding{0} // Initialize padding to zero
{
    if (validate) {
        valid = isValid(*this) ? 1 : 0;
    } else {
        // If not validating in constructor, user must call validateAndUpdateFlag later
        // or assume the data is valid. Default to 0 (invalid).
        valid = 0;
    }
}

// --- Method to validate and update the `valid` flag ---

bool TickData::validateAndUpdateFlag() {
    bool is_valid = isValid(*this);
    valid = is_valid ? 1 : 0;
    return is_valid;
}

// --- Utility Methods ---

std::string TickData::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(5); // Set precision for price display
    oss << "TickData{"
        << "time=" << time << "ms, "
        << "time_msc=" << time_msc << "us, "
        << "bid=" << bid << ", "
        << "ask=" << ask << ", "
        << "last=" << last << ", "
        << "volume=" << volume << ", "
        << "volume_real=" << volume_real << ", "
        << "flags=0x" << std::hex << flags << std::dec << ", "
        << "valid=" << static_cast<int>(valid)
        << "}";
    return oss.str();
}

double TickData::getSpread() const {
    return ask - bid;
}