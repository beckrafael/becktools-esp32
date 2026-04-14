#include "roller_blind.h"
#include <Arduino.h>
#include <FastAccelStepper.h>
#include "driver/gpio.h"

// ---------------------------------------------------------------------------
// Module-level engine + stepper (one engine can manage multiple steppers,
// but a single instance is enough for one blind).
// ---------------------------------------------------------------------------
static FastAccelStepperEngine _engine = FastAccelStepperEngine();
static FastAccelStepper *_stepper = nullptr;

// ---------------------------------------------------------------------------
// Global instance
// ---------------------------------------------------------------------------
RollerBlind rollerBlind;

// ---------------------------------------------------------------------------
// Early-boot constructor: drives EN to the *disabled* level before setup()
// to prevent a spurious step when the GPIO floats during ESP32 boot.
// The pin and active level must match what will be passed to begin().
// Adjust EN_BOOT_PIN / EN_BOOT_ACTIVE_LEVEL to match your wiring.
// ---------------------------------------------------------------------------
#include "main.h" // for EN_PIN

namespace
{
    struct EarlyEnDisable
    {
        EarlyEnDisable()
        {
            // Inactive level = !active-level. Most drivers: EN active LOW, so disable = HIGH.
            gpio_set_level(static_cast<gpio_num_t>(EN_PIN), 1);
            gpio_set_direction(static_cast<gpio_num_t>(EN_PIN), GPIO_MODE_OUTPUT);
        }
    } _earlyEnDisable;
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------
void RollerBlind::_enableDriver()
{
    if (_enPin < 0)
        return;
    digitalWrite(_enPin, _enActiveLevel ? HIGH : LOW);
}

void RollerBlind::_disableDriver()
{
    if (_enPin < 0)
        return;
    digitalWrite(_enPin, _enActiveLevel ? LOW : HIGH);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------
void RollerBlind::begin()
{
    _enPin = EN_PIN;
    _enActiveLevel = false;

    // Hold EN at inactive level atomically — no glitch during pinMode switch.
    gpio_set_level(static_cast<gpio_num_t>(EN_PIN), 1);
    gpio_set_direction(static_cast<gpio_num_t>(EN_PIN), GPIO_MODE_OUTPUT);

    // Lock STEP LOW before RMT peripheral init to prevent spurious pulses.
    gpio_set_level(static_cast<gpio_num_t>(STEP_PIN), 0);
    gpio_set_direction(static_cast<gpio_num_t>(STEP_PIN), GPIO_MODE_OUTPUT);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    _engine.init();
    _stepper = _engine.stepperConnectToPin(STEP_PIN);

    if (_stepper)
    {
        _stepper->setDirectionPin(DIR_PIN);
        _stepper->setSpeedInHz(800);
        _stepper->setAcceleration(1000);
        _stepper->forceStopAndNewPosition(0); // clear any spurious RMT state
        Serial.printf("[RollerBlind] OK — STEP=%d DIR=%d EN=%d\n",
                      STEP_PIN, DIR_PIN, EN_PIN);
    }
    else
    {
        Serial.printf("[RollerBlind] ERRO: stepperConnectToPin(%d) falhou\n", STEP_PIN);
    }
}

void RollerBlind::setSpeed(uint32_t stepsPerSecond)
{
    if (stepsPerSecond == 0)
        return;
    if (_stepper)
        _stepper->setSpeedInHz(stepsPerSecond);
    Serial.printf("[RollerBlind] setSpeed %d steps/s\n", stepsPerSecond);
}

void RollerBlind::setAcceleration(uint32_t stepsPerSecondSquared)
{
    if (stepsPerSecondSquared == 0)
        return;
    if (_stepper)
        _stepper->setAcceleration(stepsPerSecondSquared);
    Serial.printf("[RollerBlind] setAcceleration %d steps/s²\n", stepsPerSecondSquared);
}

void RollerBlind::setZero()
{
    if (_stepper)
    {
        _stepper->forceStopAndNewPosition(0);
        Serial.println("[RollerBlind] setZero — posição atual = 0");
    }
}

void RollerBlind::setMaxSteps(int32_t steps)
{
    _maxSteps = steps;
    Serial.printf("[RollerBlind] setMaxSteps %d\n", steps);
}

void RollerBlind::setInvertDirection(bool invert)
{
    _invertDirection = invert;
    Serial.printf("[RollerBlind] invertDirection = %s\n", invert ? "true" : "false");
}

bool RollerBlind::getInvertDirection() const
{
    return _invertDirection;
}

void RollerBlind::open()
{
    if (!_stepper)
        return;
    int32_t target = _invertDirection ? _maxSteps : 0;
    Serial.printf("[RollerBlind] open → posição %d\n", target);
    _enableDriver();
    _stepper->moveTo(target);
    _wasMoving = true;
}

void RollerBlind::close()
{
    if (!_stepper)
        return;
    int32_t target = _invertDirection ? 0 : _maxSteps;
    Serial.printf("[RollerBlind] close → posição %d\n", target);
    _enableDriver();
    _stepper->moveTo(target);
    _wasMoving = true;
}

void RollerBlind::setPosition(uint8_t percent)
{
    if (!_stepper)
        return;
    if (percent > 100)
        percent = 100;
    uint8_t effective = _invertDirection ? (100 - percent) : percent;
    int32_t target = (int32_t)((effective / 100.0f) * _maxSteps);
    Serial.printf("[RollerBlind] setPosition %d%% → passo %d\n", percent, target);
    _enableDriver();
    _stepper->moveTo(target);
    _wasMoving = true;
}

void RollerBlind::moveUp()
{
    if (!_stepper)
        return;
    Serial.println("[RollerBlind] moveUp (contínuo, sem limite)");
    _enableDriver();
    _wasMoving = true;
    if (!_invertDirection)
        _stepper->runForward();
    else
        _stepper->runBackward();
}

void RollerBlind::moveDown()
{
    if (!_stepper)
        return;
    Serial.println("[RollerBlind] moveDown (contínuo, sem limite)");
    _enableDriver();
    _wasMoving = true;
    if (!_invertDirection)
        _stepper->runBackward();
    else
        _stepper->runForward();
}

void RollerBlind::stop()
{
    if (!_stepper)
        return;
    Serial.println("[RollerBlind] stop (com desaceleração)");
    _stepper->stopMove(); // ramp down; driver disabled automatically by loop() when speed reaches 0
    _wasMoving = true;    // ensure loop() watches for the end of the ramp
}

void RollerBlind::loop()
{
    if (!_stepper)
        return;
    bool moving = _stepper->isRunning();
    digitalWrite(LED_PIN, moving ? HIGH : LOW);
    if (_wasMoving && !moving)
    {
        // Motor just finished decelerating — cut coil current to eliminate idle noise.
        // FastAccelStepper keeps the software position counter intact regardless of EN state.
        _disableDriver();
        Serial.printf("[RollerBlind] driver desligado — posição mantida: %d passos\n",
                      _stepper->getCurrentPosition());
        _wasMoving = false;
    }
}

bool RollerBlind::isMoving() const
{
    if (!_stepper)
        return false;
    return _stepper->isRunning();
}

int32_t RollerBlind::getPosition() const
{
    if (!_stepper)
        return 0;
    return _stepper->getCurrentPosition();
}

uint8_t RollerBlind::getPercent() const
{
    if (!_stepper || _maxSteps == 0)
        return 0;
    int32_t pos = _stepper->getCurrentPosition();
    if (pos <= 0)
        return 0;
    if (pos >= _maxSteps)
        return 100;
    return (uint8_t)((pos * 100L) / _maxSteps);
}
