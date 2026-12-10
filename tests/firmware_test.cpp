#include <array>
#include <deque>
#include <iostream>

#include "../CarWithArduino/CarWithArduino.ino"

namespace {
std::array<uint8_t, 14> levels{};
std::deque<char> received;
unsigned long nowMs;
unsigned long echoUs;
unsigned long lastEchoTimeout;
bool motorWentHigh;
int failures;

void expect(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

bool stopped() {
    return levels[10] == LOW && levels[11] == LOW &&
           levels[12] == LOW && levels[13] == LOW;
}

void resetHardware(unsigned long pulseWidth) {
    levels.fill(LOW);
    received.clear();
    nowMs = 0;
    echoUs = pulseWidth;
    lastEchoTimeout = 0;
    motorWentHigh = false;
    setup();
}

void send(char command) {
    received.push_back(command);
    loop();
}

void idleAndStopStayStillNearAnObstacle() {
    resetHardware(2000); // About 34 cm from the sensor.
    loop();
    expect(stopped() && !motorWentHigh, "an obstacle cannot start the parked car");
    send('S');
    expect(stopped() && !motorWentHigh, "an obstacle cannot override explicit stop");
}

void blockedDriveRequiresAFreshCommand() {
    resetHardware(8000);
    send('F');
    expect(levels[12] == HIGH && levels[10] == HIGH, "forward drives both sides");

    nowMs += 60;
    echoUs = 2000;
    motorWentHigh = false;
    loop();
    expect(stopped() && !motorWentHigh, "an obstacle stops forward drive without reversing");

    nowMs += 60;
    echoUs = 8000;
    motorWentHigh = false;
    loop();
    expect(stopped() && !motorWentHigh, "clearing the obstacle does not restart drive");
    send('F');
    expect(levels[12] == HIGH && levels[10] == HIGH, "a new forward command can drive after clearing");
}

void noEchoBlocksForwardAndBoundsWaiting() {
    resetHardware(0);
    send('F');
    expect(stopped() && !motorWentHigh, "a missing echo blocks forward before motor activation");
    expect(lastEchoTimeout > 0 && lastEchoTimeout <= 25000, "a missing echo waits at most 25 ms");
    send('B');
    expect(levels[13] == HIGH && levels[11] == HIGH, "explicit reverse can back away");
}

void routeCanBeStoppedBetweenSteps() {
    resetHardware(8000);
    send('1');
    expect(nowMs == 0 && levels[12] == HIGH && levels[10] == HIGH,
           "a preset starts its first step without sleeping");

    nowMs = 999;
    loop();
    expect(levels[12] == HIGH && levels[10] == HIGH, "the first step runs for one second");
    nowMs = 1000;
    loop();
    expect(levels[12] == LOW && levels[10] == HIGH, "the next step turns right");

    send('S');
    expect(stopped(), "stop interrupts an active preset immediately");
    nowMs = 2000;
    loop();
    expect(stopped(), "a stopped preset does not advance later");
}

void routeAbortsForObstacle() {
    resetHardware(8000);
    send('4');
    expect(levels[10] == HIGH, "a clear front allows a preset");

    echoUs = 2000;
    nowMs = 60;
    loop();
    expect(stopped(), "an obstacle interrupts a preset during a step");

    echoUs = 8000;
    nowMs = 1060;
    loop();
    expect(stopped(), "the interrupted preset stays cancelled when clear");
}

void presetFinishesAtTheLastStep() {
    resetHardware(8000);
    send('3');
    for (unsigned long time = 1000; time < 8000; time += 1000) {
        nowMs = time;
        loop();
        expect(levels[10] == HIGH, "a repeated turn continues through the preset");
    }
    nowMs = 8000;
    loop();
    expect(stopped(), "the preset stops when its final motion step elapses");
}
} // namespace

TestSerial Serial;

void TestSerial::begin(unsigned long) {}
int TestSerial::available() { return static_cast<int>(received.size()); }
int TestSerial::availableForWrite() { return 64; }
int TestSerial::read() {
    if (received.empty()) {
        return -1;
    }
    const int byte = received.front();
    received.pop_front();
    return byte;
}
void TestSerial::println(char) {}

void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t pin, uint8_t level) {
    levels.at(pin) = level;
    if (pin >= 10 && level == HIGH) {
        motorWentHigh = true;
    }
}
void delayMicroseconds(unsigned int) {}
void delay(unsigned long ms) { nowMs += ms; }
unsigned long millis() { return nowMs; }
unsigned long pulseIn(uint8_t, uint8_t, unsigned long timeout) {
    lastEchoTimeout = timeout;
    return echoUs;
}

int main() {
    idleAndStopStayStillNearAnObstacle();
    blockedDriveRequiresAFreshCommand();
    noEchoBlocksForwardAndBoundsWaiting();
    routeCanBeStoppedBetweenSteps();
    routeAbortsForObstacle();
    presetFinishesAtTheLastStep();
    if (failures == 0) {
        std::cout << "Firmware checks passed\n";
    }
    return failures != 0;
}
