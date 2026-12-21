#pragma once

#include "common.h"

typedef enum ParameterCommandCode : uint8_t {
    PCC_READ = 0,
    PCC_WRITE = 1,
    PCC_ACK = 2,
    PCC_NACK_INVALID_NAME = 3,
    PCC_NACK_INVALID_TYPE_FOR_NAME = 4,
    // a value is out of range, or a downstream device did not take it
    PCC_NACK_INVALID_VALUE = 5,
    // not accepted in the current state (for example, motors not off, or the
    // previous request still in progress)
    PCC_NACK_NOT_ALLOWED = 6,
    // a downstream device did not answer in time
    PCC_NACK_NO_RESPONSE = 7,
} ParameterCommandCode;
assert_size(ParameterCommandCode, 1);

typedef enum ParameterDataFormat : uint8_t {
    F32 = 0,
    VEC2_F32 = 1,
    VEC3_F32 = 2,
    VEC4_F32 = 3,
    VEC5_F32 = 4,
    VEC6_F32 = 5,
    VEC7_F32 = 6,
} ParameterDataFormat;
assert_size(ParameterDataFormat, 1);

// Each parameter's data is the listed array of f32 values, in order. Value names end in their unit. Compound units
// use _PER_ (e.g. N_PER_MPS is N/(m/s)), dimensionless values end in _RATIO, counts in _COUNT or _TICKS.
// Linear and angular versions of a value are adjacent. All std values are standard deviations (not variances).
typedef enum ParameterName : uint8_t {
    /// Drive wheel geometry. [ALPHA_RAD, BETA_RAD, DISTANCE_M, RADIUS_M]
    ///   ALPHA_RAD:  angle between the robot +y axis and the segment from the robot origin to the front-left wheel
    ///   BETA_RAD:   angle between the robot +y axis and the segment from the robot origin to the back-left wheel
    ///   DISTANCE_M: radial distance from the robot origin to the wheels
    ///   RADIUS_M:   wheel radius
    PHYS_WHEEL = 0,
    /// Body inertia. [MASS_KG, MOMENT_Z_KGM2]
    ///   MASS_KG:       robot mass, including the battery
    ///   MOMENT_Z_KGM2: moment of inertia about the robot's z axis
    PHYS_INERTIA = 1,
    /// Drive motor. [TORQUE_CONSTANT_NM_PER_A]
    ///   TORQUE_CONSTANT_NM_PER_A: motor torque per amp of phase current, used to convert wheel torque to current
    PHYS_MOTOR_TORQUE_CONSTANT = 2,
    /// Body friction model, compensated by the feed-forward.
    /// [COULOMB_LINEAR_N, COULOMB_ANGULAR_NM, VISCOUS_LINEAR_N_PER_MPS, VISCOUS_ANGULAR_NM_PER_RADPS]
    ///   COULOMB_LINEAR_N:             constant friction force opposing translation, for sideways (local y) motion and
    ///                                 scaled by a wheel-geometry direction factor in other directions
    ///   COULOMB_ANGULAR_NM:           constant friction torque opposing rotation
    ///   VISCOUS_LINEAR_N_PER_MPS:     friction force per unit linear speed, scaled by direction like COULOMB_LINEAR_N
    ///   VISCOUS_ANGULAR_NM_PER_RADPS: friction torque per unit angular speed
    FRICTION_MODEL = 3,
    /// Drive output efficiency. The feed-forward (acceleration + friction) is divided by it. [LINEAR_RATIO, ANGULAR_RATIO]
    ///   LINEAR_RATIO:  fraction of the motor force that accelerates the body in translation
    ///   ANGULAR_RATIO: fraction of the motor torque that accelerates the body in rotation
    EFFICIENCY = 4,
    /// EKF process noise, per control tick. [POS_LINEAR_M, POS_ANGULAR_RAD, VEL_LINEAR_MPS]
    ///   POS_LINEAR_M:    x and y position process noise
    ///   POS_ANGULAR_RAD: heading process noise
    ///   VEL_LINEAR_MPS:  x and y velocity process noise (the IMU accelerometer drives the velocity prediction)
    EKF_PROCESS_STD = 5,
    /// EKF measurement noise. [VISION_LINEAR_M, VISION_ANGULAR_RAD, ZUPT_MPS]
    ///   VISION_LINEAR_M:    vision x and y position noise
    ///   VISION_ANGULAR_RAD: vision heading noise
    ///   ZUPT_MPS:           noise of the zero-velocity pseudo-measurement on [vx, vy], applied while the encoders
    ///                       show linear standstill (see ENC_STANDSTILL). Smaller pulls the velocity to 0 harder
    EKF_MEASUREMENT_STD = 6,
    /// EKF delayed-measurement buffer. [DELAY_S, CORR_COEF_RATIO]
    ///   DELAY_S:         how far back the EKF state is buffered, so a late vision measurement can be applied at its
    ///                    capture time and replayed forward. Bounded by the compiled buffer length
    ///   CORR_COEF_RATIO: time constant over which the dead-reckoned output is corrected toward the delayed EKF
    ///                    estimate, as a multiple of DELAY_S
    EKF_DELAY = 7,
    /// IMU accelerometer [x, y] conditioning before it is used as the EKF input.
    /// [LPF_CUTOFF_HZ, BIAS_MAX_GYRO_RADPS, BIAS_TAU_S]
    ///   LPF_CUTOFF_HZ:       -3 dB cutoff of the low-pass filter that rejects motor and wheel vibration
    ///   BIAS_MAX_GYRO_RADPS: the bias is learned only at encoder linear standstill (see ENC_STANDSTILL) with the gyro
    ///                        rate below this, since an off-center IMU sees centripetal acceleration while rotating.
    ///                        The learned bias is removed from the EKF input
    ///   BIAS_TAU_S:          low-pass time constant of the bias estimate
    IMU_ACCEL = 8,
    /// IMU gyro calibration: the on-chip data-path offset and gain trim found by the IMU self-calibration, applied by
    /// the IMU before its output is read. Normally read for diagnostics; set by the calibration routine.
    /// [OFFSET_X_RADPS, OFFSET_Y_RADPS, OFFSET_Z_RADPS, GAIN_X_RATIO, GAIN_Y_RATIO, GAIN_Z_RATIO]
    ///   OFFSET_*_RADPS: rate offset removed from each gyro axis
    ///   GAIN_*_RATIO:   sensitivity correction factor applied to each gyro axis (1 is no correction)
    IMU_GYRO_CAL = 9,
    /// IMU accelerometer calibration: the on-chip data-path offset found by the calibration routine (robot upright and
    /// still), applied by the IMU before its output is read. Normally read for diagnostics; set by the calibration
    /// routine. [OFFSET_X_MPS2, OFFSET_Y_MPS2, OFFSET_Z_MPS2]
    ///   OFFSET_*_MPS2: acceleration offset removed from each accelerometer axis
    IMU_ACCEL_CAL = 10,
    /// Vision measurement timing. [MIN_LATENCY_S, MAX_AGE_ACCEPTANCE_S]
    ///   MIN_LATENCY_S:        minimum latency from camera capture to robot receive. Used to estimate the clock offset
    ///                         to the vision host, which places each measurement at its capture time in the EKF buffer
    ///   MAX_AGE_ACCEPTANCE_S: vision measurements older than this are rejected
    VISION_TIMING = 11,
    /// Vision outlier gate and seeding.
    /// [SEED_SAMPLES_COUNT, SEED_STD_M, ACCEPT_RADIUS_SLACK_M, ACCEPT_RADIUS_RATE_MPS, INACTIVE_THRESHOLD_S]
    ///   SEED_SAMPLES_COUNT:     consecutive vision samples needed to (re)seed the estimate
    ///   SEED_STD_M:             maximum position std of those samples, so the robot must be near-stationary to seed
    ///   ACCEPT_RADIUS_SLACK_M:  added to max linear velocity * MAX_AGE_ACCEPTANCE_S to form the gate radius around
    ///                           the estimate. Measurements outside the gate are rejected
    ///   ACCEPT_RADIUS_RATE_MPS: gate radius growth rate while no valid vision is received, so a moved robot is
    ///                           eventually accepted again
    ///   INACTIVE_THRESHOLD_S:   time without valid vision before vision is considered inactive. Control modes that
    ///                           need absolute position may stop the robot
    VISION_GATE = 12,
    /// Encoder standstill detection. [LINEAR_MPS, ANGULAR_RADPS]
    ///   LINEAR_MPS:    encoder linear speed below which the robot is at linear standstill. Enables the EKF
    ///                  zero-velocity update and accelerometer bias learning
    ///   ANGULAR_RADPS: encoder angular speed below which the robot is at angular standstill. The odometer then uses the
    ///                  encoders instead of the gyro for angular velocity
    ENC_STANDSTILL = 13,
    /// Wheel velocity measurement filter on the motor controllers. [LPF_CUTOFF_HZ]
    ///   LPF_CUTOFF_HZ: cutoff of the first-order low-pass on each encoder-measured wheel velocity. The filtered velocity
    ///                  is the only wheel velocity: it feeds the wheel velocity loop, the motor current limits, and the
    ///                  control board (state estimation, standstill detection, active brake). Lower reduces encoder
    ///                  noise but adds lag, costing wheel velocity loop phase margin
    ENC_VEL_FILTER = 14,
    /// Encoder (wheel velocity response) model per local axis: a first-order lag with gain K and time constant
    /// T * |u| + 1 ms, where u is the commanded axis velocity. The local XY velocity command is pre-compensated by
    /// inverting it. [K_X_RATIO, K_Y_RATIO, T_X_S_PER_MPS, T_Y_S_PER_MPS]
    ///   K_X_RATIO:     local x steady-state response gain (measured velocity / commanded velocity)
    ///   K_Y_RATIO:     local y steady-state response gain
    ///   T_X_S_PER_MPS: local x lag time constant per unit of commanded speed
    ///   T_Y_S_PER_MPS: local y lag time constant per unit of commanded speed
    ENC_MODEL = 15,
    /// Position feedback into the velocity setpoint, in the robot frame:
    ///   v_xy += clamp(K_LINEAR * pos_err_xy, MAX_LINEAR)
    ///   w    += clamp(K_ANGULAR * theta_err, MAX_ANGULAR) + VEL_K_ANGULAR * (w_traj - w_est)
    /// [K_LINEAR_PER_S, K_ANGULAR_PER_S, MAX_LINEAR_MPS, MAX_ANGULAR_RADPS, ANTI_JITTER_LINEAR_M,
    ///  ANTI_JITTER_ANGULAR_RAD, VEL_K_ANGULAR_RATIO]
    ///   K_LINEAR_PER_S:          xy position error gain
    ///   K_ANGULAR_PER_S:         heading error gain
    ///   MAX_LINEAR_MPS:          xy feedback magnitude clamp. With vision, the trajectory restarts from the estimate
    ///                            when the xy error exceeds MAX_LINEAR / K_LINEAR
    ///   MAX_ANGULAR_RADPS:       heading feedback clamp
    ///   ANTI_JITTER_LINEAR_M:    below this xy error, the xy feedback and acceleration feed-forward scale linearly to 0
    ///   ANTI_JITTER_ANGULAR_RAD: below this heading error, the angular feedback and feed-forward scale linearly to 0
    ///   VEL_K_ANGULAR_RATIO:     angular velocity error gain
    FB_POS = 16,
    /// Wheel velocity loop on the motor controllers, added to the commanded current. [KP_MA_PER_RADPS, KI_MA_PER_RAD,
    /// ANTI_JITTER_RADPS]
    ///   KP_MA_PER_RADPS:   proportional gain on wheel velocity error
    ///   KI_MA_PER_RAD:     integral gain on wheel velocity error
    ///   ANTI_JITTER_RADPS: below this wheel velocity error, the loop output scales linearly to 0
    FB_WHEEL_VEL = 17,
    /// Feed-forward wheel current slope limit. [MAX_SLOPE_A_PER_S]
    ///   MAX_SLOPE_A_PER_S: maximum rate of change of each wheel's feed-forward current
    FF_WHEEL_CURRENT_SLOPE_LIMIT = 18,
    /// Per-wheel current clamps. [COMMAND_MAX_A, TOTAL_MAX_A]
    ///   COMMAND_MAX_A: clamp of the commanded current on the control board (feed-forward or active brake)
    ///   TOTAL_MAX_A:   clamp of the total current on the motor controllers (commanded + wheel velocity loop)
    WHEEL_CURRENT_LIMIT = 19,
    /// Centripetal acceleration limit for position moves. [MAX_ACC_MPS2]
    ///   MAX_ACC_MPS2: the angular trajectory's velocity limit is MAX_ACC / |v_xy|, with v_xy the trajectory's linear
    ///                 velocity, re-evaluated every tick
    MAX_CENTRIPETAL_ACC = 20,
    /// Bang-bang trajectory X/Y time sync. [ANGLE_PRECISION_RAD]
    ///   ANGLE_PRECISION_RAD: maximum error of the X/Y acceleration split angle found by the time-sync bisection.
    ///                        Smaller takes more solver iterations per replan. Bounded below (~1.2e-5 rad) by the
    ///                        compiled bisection step table
    TRAJ_XY_SYNC = 21,
    /// Heading target smoothing for position moves. Small target changes are low-pass filtered, large ones are applied
    /// immediately. [TAU_S, JUMP_THRESHOLD_RAD]
    ///   TAU_S:              low-pass time constant of the heading target
    ///   JUMP_THRESHOLD_RAD: a target change between ticks larger than this bypasses the filter
    HEADING_TARGET_FILTER = 22,
    /// Body velocity output clamps, applied before conversion to wheel velocities.
    /// [MAX_LINEAR_MPS, MAX_ANGULAR_RADPS, STOP_STATE_MAX_LINEAR_MPS]
    ///   MAX_LINEAR_MPS:            per-axis x and y velocity clamp
    ///   MAX_ANGULAR_RADPS:         angular velocity clamp. Keep below the gyro full scale
    ///   STOP_STATE_MAX_LINEAR_MPS: linear speed limit during the SSL stop state (rule limit 1.5 m/s)
    BODY_VEL_LIMIT = 23,
    /// Active brake (halt and emergency stop): per-wheel current from the raw encoder velocity, independent of the
    /// state estimate. I = clamp(-KP * w, MAX_CURRENT). [KP_A_PER_RADPS, ANTI_JITTER_RADPS, MAX_CURRENT_A]
    ///   KP_A_PER_RADPS:    braking current per unit wheel velocity
    ///   ANTI_JITTER_RADPS: below this wheel velocity, the braking current scales linearly to 0
    ///   MAX_CURRENT_A:     braking current clamp
    ACTIVE_BRAKE = 24,
    /// Tracking divergence detection: trajectory vs estimate errors above which tracking is considered diverged,
    /// triggering divergence recovery (active brake, then reset).
    /// [POS_LINEAR_M, POS_ANGULAR_RAD, VEL_LINEAR_MPS, VEL_ANGULAR_RADPS]
    ///   POS_LINEAR_M:      xy position error threshold
    ///   POS_ANGULAR_RAD:   heading error threshold
    ///   VEL_LINEAR_MPS:    xy velocity error threshold
    ///   VEL_ANGULAR_RADPS: angular velocity error threshold
    ERROR_TRACKING_DIVERGENCE_THRESHOLD = 25,
    /// Tracking divergence recovery. [REST_WHEEL_VEL_RADPS, REST_DURATION_TICKS]
    ///   REST_WHEEL_VEL_RADPS: every wheel below this speed counts as stopped
    ///   REST_DURATION_TICKS:  consecutive stopped control ticks that end active braking and reset the controller
    TRACKING_DIVERGENCE_RECOVERY = 26,
    /// Command timeout. [TIMEOUT_S]
    ///   TIMEOUT_S: time without a control packet before motor commands are locked out
    COMMAND_TIMEOUT = 27,
    /// Debug: controller stage bypass, accepted only by stage-test firmware builds. Each set bit switches a controller
    /// stage off at runtime to isolate its effect. Cleared on reboot. [MASK_BITS]
    ///   MASK_BITS: bit mask, sent as an integer-valued f32 in [0, 255]:
    ///              1 ENC_MODEL     encoder model pre-compensation of the velocity command
    ///              2 ACCEL_FF      acceleration feed-forward current
    ///              4 FRICTION_FF   friction feed-forward current
    ///              8 ROT_COMP      half-tick rotation compensation
    ///             16 XY_FB         xy position feedback
    ///             32 W_FB          angular position and velocity feedback
    ///             64 ANTI_JITTER   anti-jitter scaling of the feedback and feed-forward
    ///            128 SLOPE_LIMIT   feed-forward wheel current slope limit
    DEBUG_CONTROL_STAGE_BYPASS_BIT_MASK = 28,

    // 29-31 reserved for the FF calibration excitation parameters.

    // Bench parameters, implemented only by bench test images. The control image answers them with
    // PCC_NACK_INVALID_NAME. Wheel order is FL, BL, BR, FR; wheel mask bit 0 is FL, bit 3 is FR.

    /// Bench wheel torque command.
    /// [WHEEL_MASK_BITS, MODE_ENUM, ARM_BOOL, SETPOINT_FL, SETPOINT_BL, SETPOINT_BR, SETPOINT_FR]
    ///   WHEEL_MASK_BITS: wheels under test, sent as an integer-valued f32 in [0, 15]
    ///   MODE_ENUM:       BenchMode (0 off, 1 current, 2 voltage open loop), integer-valued f32
    ///   ARM_BOOL:        nonzero arms the wheels in the mask, 0 disarms all wheels
    ///   SETPOINT_*:      per-wheel setpoint, mA in current mode, mV in voltage open loop mode. When a profile runs,
    ///                    this is its amplitude. Clamped to the image's setpoint ceiling
    BENCH_WHEEL_TORQUE = 32,
    /// Bench setpoint profile, run on the board at 1 kHz. [PROFILE_ENUM, PERIOD_MS, CYCLES_COUNT, TIMEOUT_MS]
    ///   PROFILE_ENUM: BenchProfile (0 hold, 1 step train, 2 square, 3 ramp), integer-valued f32
    ///   PERIOD_MS:    profile period
    ///   CYCLES_COUNT: profile periods to run before returning to 0; 0 runs until disarmed or timed out
    ///   TIMEOUT_MS:   armed time after which the image disarms all wheels
    BENCH_WHEEL_PROFILE = 33,
    /// Motor controller current PI constants, as raw fixed point (integer-valued f32). The host converts from
    /// physical units; the board range checks and forwards them to the motor; a read returns the motor's values.
    /// Writes are accepted only with the bench mode off and disarmed, and the motor accepts them only with its
    /// output off. A write resets the PI state. The response carries the values the motor reports after the
    /// write; PCC_NACK_INVALID_VALUE means it did not take them.
    /// [MOTOR_INDEX, KP_S07F10, KI_S05F13, ILIM_S12F0, ANTIJITTER_S12F0, FILTER_LEN], VEC6_F32
    ///   MOTOR_INDEX:      wheel index, 0 FL, 1 BL, 2 BR, 3 FR
    ///   KP_S07F10:        proportional gain, [0, 2048]. 1 current count is 9000/4096 mA and 1 output count is
    ///                     25200/4096 mV, so Kp = KP_S07F10 / 1024 * 2.8 V/A
    ///   KI_S05F13:        integral gain per 40 kHz current loop sample, [0, 2048]. Ki = KI_S05F13 / 8192 * 40000 * 2.8
    ///                     V/(A s)
    ///   ILIM_S12F0:       integrator clamp in output counts, applied symmetrically, [0, 4095] (4095 is 25.2 V)
    ///   ANTIJITTER_S12F0: current error in current counts below which the output scales linearly to 0, [0, 455]
    ///                     (455 is 1 A); 0 disables
    ///   FILTER_LEN:       current moving average length in 40 kHz samples (CCM_PARAM_CURRENT_FILTER_LEN), a power
    ///                     of two in [CCM_CURRENT_FILTER_LEN_MIN, CCM_CURRENT_FILTER_LEN_MAX]. Delay is
    ///                     (FILTER_LEN - 1) / 2 samples; the gains are tuned for one length, so they travel together
    MOTOR_CURRENT_PI = 34,
    /// Bench only. Holds one wheel's commutation at one step (CCM_PARAM_COMMUTATION_LOCK), so the rotor aligns
    /// and stays and current control runs with no back EMF. Write only with the bench off (BENCH_MODE_OFF,
    /// disarmed). While locked the bench caps that wheel at CCM_COMMUTATION_LOCK_MAX_CURRENT_MA and an arm at
    /// 10 s. The response carries the value the motor reports.
    /// [MOTOR_INDEX, HALL_CODE]
    ///   MOTOR_INDEX: wheel index, 0 FL, 1 BL, 2 BR, 3 FR
    ///   HALL_CODE:   0 unlocks; 1..6 is the hall code whose commutation step is held
    BENCH_COMMUTATION_LOCK = 35,
} ParameterName;
assert_size(ParameterName, 1);

typedef struct ParameterCommand {
    ParameterCommandCode command_code;
    ParameterDataFormat data_format;
    ParameterName parameter_name;
    union ParameterData {
        float f32;
        float vec2_f32[2];
        float vec3_f32[3];
        float vec4_f32[4];
        float vec5_f32[5];
        float vec6_f32[6];
        float vec7_f32[7];
    } data __attribute__((aligned (4)));
} ParameterCommand;
assert_size(ParameterCommand, 32);