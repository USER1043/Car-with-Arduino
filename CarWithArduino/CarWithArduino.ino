#include <Arduino.h>
#include "motor_control.h"
#include "sensor.h"

constexpr float kObstacleDistanceCm = 50.0f;
constexpr unsigned long kRangeIntervalMs = 60;
constexpr unsigned long kRouteStepMs = 1000;
constexpr unsigned long kManualCommandTimeoutMs = 750;
const char *const kRoutes[] = {"FRFRFRF", "FRRFLLFRR", "RRRRRRRR", "RRRRLLLL"};

MotorPins motorPins;
SensorPins sensorPins;
bool frontBlocked = true;
unsigned long lastRangeMs;
char activeDirection = 'S';
const char *nextRouteStep = nullptr;
unsigned long lastRouteStepMs;
unsigned long lastManualCommandMs;

static void applyDirection(char direction) {
    if (direction != activeDirection) {
        move(direction, &motorPins);
        activeDirection = direction;
    }
}

static void stopCar() {
    nextRouteStep = nullptr;
    applyDirection('S');
}

static void updateRange() {
    const unsigned long now = millis();
    if (now - lastRangeMs < kRangeIntervalMs) {
        return;
    }

    lastRangeMs = now;
    // pulseIn returns zero when no echo arrives.
    frontBlocked = readUltrasonicDistance(&sensorPins) <= kObstacleDistanceCm;
    if (frontBlocked && (nextRouteStep || activeDirection != 'B')) {
        stopCar();
    }
}

static void readCommand() {
    if (Serial.available() == 0) {
        return;
    }

    const char incoming = Serial.read();
    if (Serial.availableForWrite() >= 3) {
        Serial.println(incoming);
    }

    if (incoming == 'S') {
        stopCar();
    } else if (frontBlocked && incoming != 'B') {
        return;
    } else if (incoming >= '1' && incoming <= '4') {
        nextRouteStep = kRoutes[incoming - '1'];
        lastRouteStepMs = millis() - kRouteStepMs;
    } else if (incoming == 'F' || incoming == 'B' || incoming == 'L' || incoming == 'R') {
        nextRouteStep = nullptr;
        lastManualCommandMs = millis();
        applyDirection(incoming);
    }
}

static void advanceRoute() {
    const unsigned long now = millis();
    if (!nextRouteStep || now - lastRouteStepMs < kRouteStepMs) {
        return;
    }

    const char direction = *nextRouteStep++;
    lastRouteStepMs = now;
    if (direction == '\0') {
        stopCar();
    } else {
        applyDirection(direction);
    }
}

void setup() {
    motorPins.leftForward = 12;
    motorPins.leftReverse = 13;
    motorPins.rightForward = 10;
    motorPins.rightReverse = 11;
    sensorPins.trig = 2;
    sensorPins.echo = 3;

    pinMode(motorPins.leftForward, OUTPUT);
    pinMode(motorPins.leftReverse, OUTPUT);
    pinMode(motorPins.rightForward, OUTPUT);
    pinMode(motorPins.rightReverse, OUTPUT);
    pinMode(sensorPins.trig, OUTPUT);
    pinMode(sensorPins.echo, INPUT);

    move('S', &motorPins);
    activeDirection = 'S';
    nextRouteStep = nullptr;
    frontBlocked = true;
    lastRangeMs = millis() - kRangeIntervalMs;
    Serial.begin(9600);
}

void loop() {
    updateRange();
    readCommand();
    advanceRoute();
    if (!nextRouteStep && activeDirection != 'S' &&
        millis() - lastManualCommandMs >= kManualCommandTimeoutMs) {
        stopCar();
    }
}
