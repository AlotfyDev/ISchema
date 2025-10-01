
#ifndef __TICKDATA_HPP__
#define __TICKDATA_HPP__

// TickData.h
#pragma once

#include <cstdint>
#include <string> // If you need symbol name inside TickData itself, though often not

#pragma pack(push, 1)
struct TickData {
    // --- Data Members (كما كانت) ---
    int64_t     time;          // epoch ms
    double      bid;
    double      ask;
    double      last;
    int64_t     volume;
    int64_t     time_msc;      // epoch microseconds - مهم جدًا للدقة
    uint32_t    flags;
    double      volume_real;
    uint8_t     valid;         // <<< جديد: نخليه يشير لنتيجة الـ validation
    uint8_t     padding[11];   // علشان نخلي الـ size ثابت وmultiple of 4/8

    // --- Static Validator Method (الجديد) ---
    /**
     * @brief Validates the fields of a TickData struct.
     * 
     * Checks if bid/ask are positive, timestamp is reasonable, volume is non-negative, etc.
     * Does not modify the struct itself.
     * 
     * @param tick The TickData to validate.
     * @return true if the tick is considered valid, false otherwise.
     */
    static bool isValid(const TickData& tick);

    // --- Constructor (اختياري، علشان نسهل الاستخدام) ---
    /**
     * @brief Constructs a TickData and optionally validates it.
     * 
     * @param validate If true, calls isValid() and sets the `valid` flag.
     */
    TickData(
        int64_t t = 0, double b = 0.0, double a = 0.0, double l = 0.0,
        int64_t vol = 0, int64_t t_msc = 0, uint32_t f = 0,
        double vol_r = 0.0, bool validate = true
    );

    // --- Method to validate and update the `valid` flag ---
    /**
     * @brief Validates this TickData instance and updates the `valid` flag.
     * 
     * @return The result of the validation (true if valid, false otherwise).
     */
    bool validateAndUpdateFlag();

    // --- Utility Methods (اختيارية) ---
    /**
     * @brief Gets a human-readable string representation of the tick (for debugging).
     * @return A string like "EURUSD: Bid=1.1234, Ask=1.1235, Time=...".
     */
    std::string toString() const; // Requires #include <string> and <sstream>

    /**
     * @brief Calculates the spread (ask - bid).
     * @return The spread.
     */
    double getSpread() const;
};
#pragma pack(pop)

// Static assertions to ensure size is as expected (helpful for debugging)
static_assert(sizeof(TickData) == 72, "TickData size is not 72 bytes as expected!");

#endif // __TICKDATA_HPP__