#include "alert_leds.h"

#include "../shared/pins.h"

namespace {
constexpr size_t NUM_LED_PINS = sizeof(LED_PINS) / sizeof(LED_PINS[0]);
constexpr uint32_t BLINK_INTERVAL_MS = 150;

bool wasAlertActive = false;
uint32_t lastStepAt = 0;
bool blinkState = false;
size_t chaseIndex = 0;

void turnOffAllLeds() {
  for (const uint8_t pin : LED_PINS) {
    analogWrite(pin, 0);
  }
}

void setAllLeds(bool isOn) {
  const uint8_t pwm = isOn ? 255 : 0;
  for (const uint8_t pin : LED_PINS) {
    analogWrite(pin, pwm);
  }
}
}  // namespace

void initAlertLeds() {
  for (const uint8_t pin : LED_PINS) {
    pinMode(pin, OUTPUT);
    analogWrite(pin, 0);
  }
}

void updateAlertLeds(const SystemState& state) {
  const uint32_t now = millis();

  // Priority 1: Alarm ringing -> fast blink all LEDs every 150 ms
  if (state.alarmRinging) {
    wasAlertActive = true;
    if (now - lastStepAt >= BLINK_INTERVAL_MS) {
      lastStepAt = now;
      blinkState = !blinkState;
      setAllLeds(blinkState);
    }
    return;
  }

  // Priority 2: Countdown timer finished -> sequential chase across LEDs every 150 ms
  if (state.timerFinished) {
    wasAlertActive = true;
    if (now - lastStepAt >= BLINK_INTERVAL_MS) {
      lastStepAt = now;
      turnOffAllLeds();
      if (NUM_LED_PINS > 0) {
        analogWrite(LED_PINS[chaseIndex], 255);
        chaseIndex = (chaseIndex + 1) % NUM_LED_PINS;
      }
    }
    return;
  }

  // Idle: clear LEDs once when alerts end, then yield control back to sun_lamp
  if (wasAlertActive) {
    turnOffAllLeds();
    wasAlertActive = false;
  }
  blinkState = false;
  chaseIndex = 0;
}
