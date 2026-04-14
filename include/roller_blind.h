#ifndef ROLLER_BLIND_H
#define ROLLER_BLIND_H

#include <stdint.h>

// ---------------------------------------------------------------------------
// RollerBlind
//
// Wraps FastAccelStepper to manage a roller blind with:
//   - absolute step position (0 = fully open, maxSteps = fully closed)
//   - percentage API  (0 % = open, 100 % = closed)
//   - smooth stop with deceleration
// ---------------------------------------------------------------------------

class RollerBlind {
public:
    // Setup — must be called once in setup() before any other method.
    // Pins are read from main.h (STEP_PIN, DIR_PIN, EN_PIN).
    void begin();

    // ---- Configuration -------------------------------------------------------

    // Target speed in steps/second (default 1000)
    void setSpeed(uint32_t stepsPerSecond);

    // Acceleration in steps/s² (default 2000)
    void setAcceleration(uint32_t stepsPerSecondSquared);

    // Declare current motor position as the zero / fully-open point
    void setZero();

    // Define how many steps correspond to fully closed (100 %)
    void setMaxSteps(int32_t steps);

    // ---- Movement ------------------------------------------------------------

    // Open fully (move to position 0)
    void open();

    // Close fully (move to max steps)
    void close();

    // Move to a percentage: 0 = open, 100 = closed
    void setPosition(uint8_t percent);

    // Move up (toward open) indefinitely until stop() is called
    void moveUp();

    // Move down (toward closed) indefinitely until stop() is called
    void moveDown();

    // Stop with deceleration ramp
    void stop();

    // Must be called from the main loop() to auto-disable driver after stop.
    // Disabling EN cuts coil current (eliminates idle noise) without losing
    // the software step counter maintained by FastAccelStepper.
    void loop();

    // Invert all directions so that "up" and "down" respond correctly
    // when the motor is mounted in the opposite orientation.
    void setInvertDirection(bool invert);
    bool getInvertDirection() const;

    // ---- Status --------------------------------------------------------------

    bool    isMoving()    const;
    int32_t getPosition() const;   // current position in steps
    uint8_t getPercent()  const;   // current position as 0-100 %

private:
    void     _enableDriver();
    void     _disableDriver();

    int      _enPin         = -1;
    bool     _enActiveLevel    = false;   // level to write to ENABLE the driver
    int32_t  _maxSteps         = 10000;
    bool     _invertDirection  = false;
    bool     _wasMoving        = false;   // tracks transition moving→stopped
};

extern RollerBlind rollerBlind;

#endif // ROLLER_BLIND_H
