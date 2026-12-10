#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>

// Struct for sensor pins
struct SensorPins {
    int trig;
    int echo;
};

constexpr unsigned long kEchoTimeoutUs = 25000;

// Function to read distance from the ultrasonic sensor
inline float readUltrasonicDistance(const SensorPins *sensor) {
    digitalWrite(sensor->trig, LOW);
    delayMicroseconds(2);
    digitalWrite(sensor->trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(sensor->trig, LOW);

    const unsigned long duration = pulseIn(sensor->echo, HIGH, kEchoTimeoutUs);
    return duration * 0.0172f;
}

#endif // SENSOR_H
