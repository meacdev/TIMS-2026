#include <Arduino.h>
#include <Bluepad32.h>

#include "Motors.h"
#include "config.h"

namespace {

struct ControllerInput {
    int throttleAxis = 0;
    int steeringAxis = 0;
    int turboTrigger = 0;
    bool brake = false;
};

ControllerPtr controllers[Config::kMaxControllers];
ControllerInput input;
ControllerInput lastPrintedInput;
uint32_t lastDataMs = 0;
uint32_t lastPrintMs = 0;
uint32_t lastStatsMs = 0;
uint32_t updatesInWindow = 0;
bool motorsBraked = false;

void logLine(const char* message) {
    if (Config::kDebugEnabled) {
        Serial.println(message);
    }
}

bool sameInput(const ControllerInput& a, const ControllerInput& b) {
    return a.throttleAxis == b.throttleAxis
        && a.steeringAxis == b.steeringAxis
        && a.turboTrigger == b.turboTrigger
        && a.brake == b.brake;
}

ControllerPtr activeController() {
    for (ControllerPtr controller : controllers) {
        if (controller != nullptr) {
            return controller;
        }
    }
    return nullptr;
}

void onControllerConnected(ControllerPtr controller) {
    for (ControllerPtr& slot : controllers) {
        if (slot == nullptr) {
            slot = controller;
            lastDataMs = millis();
            logLine("Controle conectado");
            return;
        }
    }
    controller->disconnect();
    logLine("Controle extra recusado");
}

void onControllerDisconnected(ControllerPtr controller) {
    for (ControllerPtr& slot : controllers) {
        if (slot == controller) {
            slot = nullptr;
            logLine("Controle desconectado");
            return;
        }
    }
}

bool readController(ControllerPtr controller, uint32_t nowMs) {
    if (controller == nullptr || !controller->isConnected() || !controller->hasData() || !controller->isGamepad()) {
        return false;
    }

    input.throttleAxis = -controller->axisY();
    input.steeringAxis = controller->axisRX();
    input.turboTrigger = controller->throttle();
    input.brake = controller->l1();
    lastDataMs = nowMs;
    return true;
}

bool hasSignal(ControllerPtr controller, uint32_t nowMs) {
    return controller != nullptr && nowMs - lastDataMs <= Config::kSignalTimeoutMs;
}

void brakeOnce() {
    if (!motorsBraked) {
        motorsBrake();
        motorsBraked = true;
    }
}

void updateMotors(bool newData, bool signal) {
    if (!signal || motorsFault()) {
        brakeOnce();
        return;
    }

    if (!newData) {
        return;
    }

    if (input.brake) {
        brakeOnce();
        return;
    }

    const bool turbo = input.turboTrigger > Config::kTurboTriggerThreshold;
    const WheelPower power = motorsMix(input.throttleAxis, input.steeringAxis, turbo);
    motorsDrive(power.left, power.right);
    motorsBraked = false;
}

void printInput(uint32_t nowMs) {
    if (!Config::kDebugEnabled || nowMs - lastPrintMs < Config::kPrintIntervalMs) {
        return;
    }

    if (sameInput(input, lastPrintedInput)) {
        return;
    }

    Serial.printf("throttle=%d steering=%d r2=%d l1=%d\n",
                  input.throttleAxis, input.steeringAxis, input.turboTrigger, input.brake ? 1 : 0);
    lastPrintedInput = input;
    lastPrintMs = nowMs;
}

void printStats(uint32_t nowMs, bool signal) {
    const uint32_t elapsedMs = nowMs - lastStatsMs;
    if (!Config::kDebugEnabled || elapsedMs < Config::kStatsIntervalMs) {
        return;
    }

    Serial.printf("atualizacoes_por_s=%u sinal=%d\n",
                  static_cast<unsigned>(updatesInWindow * 1000UL / elapsedMs), signal ? 1 : 0);
    updatesInWindow = 0;
    lastStatsMs = nowMs;
}

}

void setup() {
    if (Config::kDebugEnabled) {
        Serial.begin(Config::kSerialBaud);
    }

    if (!motorsBegin()) {
        logLine("Falha ao iniciar os motores");
    }

    BP32.setup(&onControllerConnected, &onControllerDisconnected);
    BP32.enableVirtualDevice(false);
}

void loop() {
    const bool dataUpdated = BP32.update();
    const uint32_t nowMs = millis();

    ControllerPtr controller = activeController();
    const bool newData = dataUpdated && readController(controller, nowMs);
    const bool signal = hasSignal(controller, nowMs);

    if (newData) {
        ++updatesInWindow;
    }

    updateMotors(newData, signal);
    printInput(nowMs);
    printStats(nowMs, signal);

    delay(Config::kLoopPauseMs);
}