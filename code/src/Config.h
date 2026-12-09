#pragma once

#include <Arduino.h>

#define BOARD_DRV8833

#if defined(BOARD_DRV8833) && defined(BOARD_TB6612)
#error "Defina apenas uma placa em config.h"
#endif

#if !defined(BOARD_DRV8833) && !defined(BOARD_TB6612)
#error "Defina BOARD_DRV8833 ou BOARD_TB6612 em config.h"
#endif

namespace Pins {

#if defined(BOARD_DRV8833)

constexpr uint8_t kLedGreen = 18;
constexpr uint8_t kLedRed = 19;
constexpr uint8_t kBuzzer = 4;

constexpr uint8_t kLeftIn1 = 25;
constexpr uint8_t kLeftIn2 = 26;
constexpr uint8_t kRightIn1 = 27;
constexpr uint8_t kRightIn2 = 14;

constexpr uint8_t kDriverEnable = 33;
constexpr uint8_t kDriverFault = 32;

#else

constexpr uint8_t kLedGreen = 25;
constexpr uint8_t kLedRed = 26;
constexpr uint8_t kBuzzer = 14;

constexpr uint8_t kPwmA = 23;
constexpr uint8_t kAin1 = 19;
constexpr uint8_t kAin2 = 18;

constexpr uint8_t kPwmB = 22;
constexpr uint8_t kBin1 = 21;
constexpr uint8_t kBin2 = 4;

constexpr uint8_t kStandby = 5;

#endif

}

namespace Config {

constexpr uint32_t kSerialBaud = 115200;
constexpr uint32_t kLoopPauseMs = 1;

constexpr uint8_t kMaxControllers = 1;
constexpr uint32_t kSignalTimeoutMs = 200;

constexpr int kAxisRange = 512;
constexpr int kTurboTriggerThreshold = 200;
constexpr int kDeadZone = 40;

constexpr bool kDebugEnabled = true;
constexpr uint32_t kPrintIntervalMs = 100;
constexpr uint32_t kStatsIntervalMs = 1000;

constexpr int kFullPower = 100;
constexpr int kLimitedPower = 70;
constexpr int kTurboPower = 100;

constexpr bool kLeftInverted = false;
constexpr bool kRightInverted = false;

constexpr uint8_t kLeftPwmChannel = 0;
constexpr uint8_t kRightPwmChannel = 2;

constexpr uint8_t kBuzzerPwmChannel = 8;
constexpr uint32_t kBuzzerBaseFrequencyHz = 2000;
constexpr uint8_t kBuzzerResolutionBits = 8;
constexpr uint32_t kBeepFrequencyHz = 2500;
constexpr uint32_t kBeepDurationMs = 120;
constexpr uint32_t kBeepGapMs = 100;

constexpr uint8_t kConnectedBeeps = 1;
constexpr uint8_t kDisconnectedBeeps = 2;
constexpr uint8_t kFaultBeeps = 3;
constexpr uint32_t kFaultAlertPeriodMs = 1500;
constexpr uint32_t kFaultBlinkPeriodMs = 250;

}