#include <Arduino.h>

const uint8_t BUTTON_PIN = 2;
const uint8_t BUZZER_PIN = 8;
const uint8_t SIGNAL_PIN = 7;

const unsigned long DEBOUNCE_MS = 40;
const unsigned long SIGNAL_PULSE_MS = 300;

bool stableButtonState = HIGH;
bool lastReading = HIGH;
bool signalPulseActive = false;
unsigned long lastDebounceMs = 0;
unsigned long signalPulseStartMs = 0;

void startSignalPulse() {
  digitalWrite(SIGNAL_PIN, HIGH);
  signalPulseActive = true;
  signalPulseStartMs = millis();
  Serial.println("Boton presionado: buzzer ON, pulso logico ON");
}

void updateSignalPulse() {
  if (!signalPulseActive) {
    return;
  }

  if (millis() - signalPulseStartMs >= SIGNAL_PULSE_MS) {
    digitalWrite(SIGNAL_PIN, LOW);
    signalPulseActive = false;
    Serial.println("Pulso logico OFF");
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SIGNAL_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(SIGNAL_PIN, LOW);

  Serial.println("Arduino buzzer/pulso listo");
}

void loop() {
  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastDebounceMs = millis();
  }

  if (millis() - lastDebounceMs >= DEBOUNCE_MS && reading != stableButtonState) {
    stableButtonState = reading;

    if (stableButtonState == LOW) {
      digitalWrite(BUZZER_PIN, HIGH);
      startSignalPulse();
    } else {
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("Boton liberado: buzzer OFF");
    }
  }

  lastReading = reading;
  updateSignalPulse();
}
