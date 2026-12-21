#pragma once

#include "common.h"

// Bench test state, sent by test images only (CC_BENCH_TELEMETRY). The control
// image never sends it. Each BenchTelemetry pairs with the ExtendedTelemetry
// that carries the same timestamp, which holds the wheel data.
//
// Wheel arrays are ordered FL, BL, BR, FR, matching ExtendedTelemetry.

typedef enum BenchMode : uint8_t {
    BENCH_MODE_OFF = 0,
    BENCH_MODE_CURRENT = 1,             // setpoints in mA, closed loop current
    BENCH_MODE_VOLTAGE_OPEN_LOOP = 2,   // setpoints in mV, open loop voltage
} BenchMode;
assert_size(BenchMode, 1);

typedef enum BenchProfile : uint8_t {
    BENCH_PROFILE_HOLD = 0,
    BENCH_PROFILE_STEP_TRAIN = 1,
    BENCH_PROFILE_SQUARE = 2,
    BENCH_PROFILE_RAMP = 3,
} BenchProfile;
assert_size(BenchProfile, 1);

// BenchTelemetry::state bits
#define BENCH_STATE_ARMED              (1U << 0)
#define BENCH_STATE_PROFILE_RUNNING    (1U << 1)
#define BENCH_STATE_TIMED_OUT          (1U << 2)
#define BENCH_STATE_DISARMED_ON_ERROR  (1U << 3)
// a wheel under test has commutation locked (BENCH_COMMUTATION_LOCK)
#define BENCH_STATE_COMMUTATION_LOCK   (1U << 4)

typedef struct BenchTelemetry {
    // equals the ExtendedTelemetry timestamp this packet pairs with
    uint32_t timestamp_us_lo;
    uint32_t timestamp_us_hi;
    // 8 bytes

    // BenchMode
    uint8_t mode;
    // BENCH_STATE_* bits
    uint8_t state;
    // wheels under test, bit 0 FL, bit 1 BL, bit 2 BR, bit 3 FR
    uint8_t wheel_mask;
    // BenchProfile
    uint8_t profile;
    // 4 bytes

    // CcmResponse::seq_num each wheel's data came from, to spot stale or
    // duplicated motor data
    uint8_t motor_seq[4];
    // 4 bytes

    // setpoint sent to each wheel this tick, after the profile is applied.
    // mA in BENCH_MODE_CURRENT, mV in BENCH_MODE_VOLTAGE_OPEN_LOOP
    int16_t applied_setpoint[4];
    // 8 bytes
} BenchTelemetry;
assert_size(BenchTelemetry, 24);
