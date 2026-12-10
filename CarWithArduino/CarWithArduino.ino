#include <Arduino.h>
#include "motor_control.h"
#include "sensor.h"

// Global instances of structs
MotorPins motorPins;
SensorPins sensorPins;

constexpr float kObstacleDistanceCm = 50.0f;
constexpr unsigned long kRangeIntervalMs = 60;

char cmd = 'S';
bool frontBlocked = true;
unsigned long lastRangeMs;

void setup()
{
    // Initialize motor pins
    motorPins.leftForward = 12;
    motorPins.leftReverse = 13;
    motorPins.rightForward = 10;
    motorPins.rightReverse = 11;

    // Initialize sensor pins
    sensorPins.trig = 2;
    sensorPins.echo = 3;

    // Set pin modes for motor control
    pinMode(motorPins.leftForward, OUTPUT);
    pinMode(motorPins.leftReverse, OUTPUT);
    pinMode(motorPins.rightForward, OUTPUT);
    pinMode(motorPins.rightReverse, OUTPUT);

    // Initialize sensor pins
    pinMode(sensorPins.trig, OUTPUT);
    pinMode(sensorPins.echo, INPUT);

    move('S', &motorPins);
    cmd = 'S';
    frontBlocked = true;
    lastRangeMs = millis() - kRangeIntervalMs;
    Serial.begin(9600); // Initialize serial communication
}

void loop()
{
    const unsigned long now = millis();
    if (now - lastRangeMs >= kRangeIntervalMs)
    {
        lastRangeMs = now;
        // pulseIn returns zero when no echo arrives.
        frontBlocked = readUltrasonicDistance(&sensorPins) <= kObstacleDistanceCm;
        if (frontBlocked && cmd != 'B')
        {
            cmd = 'S';
            move(cmd, &motorPins);
        }
    }

    if (Serial.available() > 0)
    {
        const char incoming = Serial.read();
        Serial.println(incoming);
        if (frontBlocked && incoming != 'S' && incoming != 'B')
        {
            return;
        }
        cmd = incoming;

        if (cmd == '1')
        {
            char path1[] = {'F', 'R', 'F', 'R', 'F', 'R', 'F', 'S'};
            for (char direction : path1)
            {
                move(direction, &motorPins);
                delay(1000);
            }
        }
        else if (cmd == '2')
        {
            char path2[] = {'F', 'R', 'R', 'F', 'L', 'L', 'F', 'R', 'R', 'S'};
            for (char direction : path2)
            {
                move(direction, &motorPins);
                delay(1000);
            }
        }
        else if (cmd == '3')
        {
            char path3[] = {'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'S'};
            for (char direction : path3)
            {
                move(direction, &motorPins);
                delay(1000);
            }
        }
        else if (cmd == '4')
        {
            char path4[] = {'R', 'R', 'R', 'R', 'L', 'L', 'L', 'L', 'S'};
            for (char direction : path4)
            {
                move(direction, &motorPins);
                delay(1000);
            }
        }
        else
        {
            move(cmd, &motorPins);
        }
    }
}
