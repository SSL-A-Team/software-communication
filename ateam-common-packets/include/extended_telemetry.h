#pragma once

#include "common.h"
#include "body_control.h"
#include "kicker.h"
#include "power.h"
#include "stspin_current.h"

typedef struct ExtendedTelemetry {
    uint32_t timestamp_us_lo;
    uint32_t timestamp_us_hi;
    // 8 bytes

    PowerTelemetry power_status;
    // 28 bytes

    CcmTelemetry front_left_motor;
    CcmTelemetry back_left_motor;
    CcmTelemetry back_right_motor;
    CcmTelemetry front_right_motor;
    // 60 bytes each

    // Current-sense estimates for the four wheels, in the same order as the
    // CcmTelemetry above (FL, BL, BR, FR). Kept out of CcmTelemetry so that
    // CcmTelemetry and the kicker's dribbler entry stay unchanged.
    CcmCurrentSenseTelemetry wheel_current_sense[4];
    // 16 bytes each

    BodyControlExtendedTelemetry body_control_telemetry;
    // 196 bytes

    KickerTelemetry kicker_status;
    // 76 bytes
} ExtendedTelemetry;
assert_size(ExtendedTelemetry, 8 + 28 + 4*60 + 4*16 + 196 + 76);
