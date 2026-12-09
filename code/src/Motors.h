#pragma once

#include <Arduino.h>

#include "Config.h"

#if defined(BOARD_DRV8833)
#include <Cdrv8833.h>
#else
#include <L298NX2.h>
#endif

struct WheelPower {
    int left;
    int right;
};

inline bool& motorsReady() {
    static bool ready = false;
    return ready;
}

inline int motorsShapeAxis(int axis) {
    const int magnitude = abs(axis);
    if (magnitude <= Config::kDeadZone) {
        return 0;
    }

    const int clamped = min(magnitude, Config::kAxisRange);
    const int scaled = (clamped - Config::kDeadZone) * Config::kAxisRange / (Config::kAxisRange - Config::kDeadZone);
    return axis < 0 ? -scaled : scaled;
}

inline WheelPower motorsMix(int throttleAxis, int steeringAxis, bool turbo) {
    const int maxPower = turbo ? Config::kTurboPower : Config::kLimitedPower;

    const int throttle = motorsShapeAxis(throttleAxis) * maxPower / Config::kAxisRange;
    const int steering = motorsShapeAxis(steeringAxis) * maxPower / Config::kAxisRange;

    int left = throttle + steering;
    int right = throttle - steering;

    const int peak = max(abs(left), abs(right));
    if (peak > maxPower) {
        left = left * maxPower / peak;
        right = right * maxPower / peak;
    }

    return WheelPower{left, right};
}

#if defined(BOARD_DRV8833)

inline Cdrv8833& motorsLeft() {
    static Cdrv8833 motor;
    return motor;
}

inline Cdrv8833& motorsRight() {
    static Cdrv8833 motor;
    return motor;
}

inline bool motorsBegin() {
    pinMode(Pins::kDriverEnable, OUTPUT);
    digitalWrite(Pins::kDriverEnable, LOW);
    pinMode(Pins::kDriverFault, INPUT_PULLUP);

    const bool leftReady = motorsLeft().init(Pins::kLeftIn1, Pins::kLeftIn2, Config::kLeftPwmChannel, Config::kLeftInverted);
    const bool rightReady = motorsRight().init(Pins::kRightIn1, Pins::kRightIn2, Config::kRightPwmChannel, Config::kRightInverted);

    if (!leftReady || !rightReady) {
        motorsReady() = false;
        return false;
    }

    motorsLeft().setDecayMode(drv8833DecaySlow);
    motorsRight().setDecayMode(drv8833DecaySlow);
    motorsLeft().stop();
    motorsRight().stop();

    digitalWrite(Pins::kDriverEnable, HIGH);
    motorsReady() = true;
    return true;
}

inline void motorsDrive(int leftPower, int rightPower) {
    if (!motorsReady()) {
        return;
    }
    motorsLeft().move(constrain(leftPower, -Config::kFullPower, Config::kFullPower));
    motorsRight().move(constrain(rightPower, -Config::kFullPower, Config::kFullPower));
}

inline void motorsBrake() {
    if (!motorsReady()) {
        return;
    }
    motorsLeft().brake();
    motorsRight().brake();
}

inline void motorsStop() {
    if (!motorsReady()) {
        return;
    }
    motorsLeft().stop();
    motorsRight().stop();
}

inline bool motorsFault() {
    return !motorsReady() || digitalRead(Pins::kDriverFault) == LOW;
}

#else

namespace MotorsInternal {

constexpr int kMaxDuty = 255;

inline L298NX2& driver() {
    static L298NX2 motors(Pins::kPwmA, Pins::kAin1, Pins::kAin2, Pins::kPwmB, Pins::kBin1, Pins::kBin2);
    return motors;
}

inline unsigned short toDuty(int power) {
    return static_cast<unsigned short>(abs(power) * kMaxDuty / Config::kFullPower);
}

}

inline bool motorsBegin() {
    pinMode(Pins::kStandby, OUTPUT);
    digitalWrite(Pins::kStandby, LOW);

    MotorsInternal::driver().stopA();
    MotorsInternal::driver().stopB();

    digitalWrite(Pins::kStandby, HIGH);
    motorsReady() = true;
    return true;
}

inline void motorsDrive(int leftPower, int rightPower) {
    if (!motorsReady()) {
        return;
    }

    const int left = constrain(Config::kLeftInverted ? -leftPower : leftPower, -Config::kFullPower, Config::kFullPower);
    const int right = constrain(Config::kRightInverted ? -rightPower : rightPower, -Config::kFullPower, Config::kFullPower);

    MotorsInternal::driver().setSpeedA(MotorsInternal::toDuty(left));
    if (left > 0) {
        MotorsInternal::driver().forwardA();
    } else if (left < 0) {
        MotorsInternal::driver().backwardA();
    } else {
        MotorsInternal::driver().stopA();
    }

    MotorsInternal::driver().setSpeedB(MotorsInternal::toDuty(right));
    if (right > 0) {
        MotorsInternal::driver().forwardB();
    } else if (right < 0) {
        MotorsInternal::driver().backwardB();
    } else {
        MotorsInternal::driver().stopB();
    }
}

inline void motorsBrake() {
    if (!motorsReady()) {
        return;
    }

    MotorsInternal::driver().setSpeedA(MotorsInternal::kMaxDuty);
    MotorsInternal::driver().forwardA();
    digitalWrite(Pins::kAin2, HIGH);

    MotorsInternal::driver().setSpeedB(MotorsInternal::kMaxDuty);
    MotorsInternal::driver().forwardB();
    digitalWrite(Pins::kBin2, HIGH);
}

inline void motorsStop() {
    if (!motorsReady()) {
        return;
    }
    MotorsInternal::driver().stopA();
    MotorsInternal::driver().stopB();
}

inline bool motorsFault() {
    return !motorsReady();
}

#endif