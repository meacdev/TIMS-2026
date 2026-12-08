#include <Arduino.h>

#include "DriveMixer.h"
#include "GamepadInput.h"
#include "IMotorDriver.h"
#include "SafetyMonitor.h"
#include "StatusIndicator.h"
#include "config.h"

#if defined(BOARD_DRV8833)
#include "Drv8833Driver.h"
#else
#include "Tb6612Driver.h"
#endif

namespace {

#if defined(BOARD_DRV8833)
Drv8833Driver motorDriver;
#else
Tb6612Driver motorDriver;
#endif

GamepadInput gamepad;
SafetyMonitor safetyMonitor(gamepad, motorDriver);
StatusIndicator statusIndicator;
bool motorsHeld = false;

void handleLinkEvent(uint32_t nowMs) {
    switch (gamepad.consumeEvent()) {
        case LinkEvent::Connected:
            statusIndicator.notifyConnected(nowMs);
            Serial.println("Controle conectado");
            break;
        case LinkEvent::Disconnected:
            statusIndicator.notifyDisconnected(nowMs);
            Serial.println("Controle desconectado");
            break;
        case LinkEvent::None:
            break;
    }
}

void applyMotors(bool hasNewData) {
    if (!safetyMonitor.motorsAllowed()) {
        if (!motorsHeld) {
            motorDriver.brake();
            motorsHeld = true;
        }
        return;
    }

    if (!hasNewData) {
        return;
    }

    motorsHeld = false;
    const GamepadState& input = gamepad.state();

    if (input.brake) {
        motorDriver.brake();
        return;
    }

    const WheelPower power = DriveMixer::mix(input.throttleAxis, input.steeringAxis, input.turbo);
    motorDriver.drive(power.left, power.right);
}

}

void setup() {
    Serial.begin(Config::kSerialBaud);

    statusIndicator.begin();

    if (motorDriver.begin()) {
        motorDriver.enable();
    } else {
        Serial.println("Falha ao iniciar o driver de motores");
    }

    gamepad.begin();
}

void loop() {
    const bool hasNewData = gamepad.update();
    const uint32_t nowMs = millis();

    handleLinkEvent(nowMs);
    safetyMonitor.update(nowMs);
    applyMotors(hasNewData);
    statusIndicator.update(safetyMonitor.reason(), nowMs);

    delay(Config::kLoopPauseMs);
}