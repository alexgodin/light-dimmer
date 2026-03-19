#include <Arduino.h>
#include <math.h>
#include <Adafruit_DotStar.h>

const int tipPin = 3;
const int buttonPin = A2;
Adafruit_DotStar dotstar(1, 41, 40, DOTSTAR_BGR);
const int steps = 500;
const int pwmMax = 4095;
const int pwmFloor = 0;
const unsigned long onDurationMs = 15UL * 60 * 1000;
const unsigned long fadeDurationMs = 3000;
const unsigned long debounceMs = 50;

enum FadeDirection { FADE_IN, FADE_OUT };

bool lightOn = false;
unsigned long turnOffAt = 0;
bool lastReading = HIGH;
bool buttonState = HIGH;
unsigned long lastDebounceTime = 0;

void fade(FadeDirection direction, unsigned long timeMs) {
  Serial.println(direction == FADE_IN ? "Fade in start" : "Fade out start");
  unsigned long stepDelay = timeMs / steps;
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    if (direction == FADE_OUT) t = 1.0 - t;
    int pwm = pwmFloor + (int)(t * t * t * (pwmMax - pwmFloor));
    analogWrite(tipPin, pwm);
    dotstar.setPixelColor(0, 0, 0, 255); // blue during fade
    dotstar.show();
    delay(stepDelay);
  }
  if (direction == FADE_OUT) {
    analogWrite(tipPin, 0);
    dotstar.setPixelColor(0, 255, 0, 0); // red when off
  } else {
    dotstar.setPixelColor(0, 0, 255, 0); // green when on
  }
  dotstar.show();
  Serial.println(direction == FADE_IN ? "Fade in done" : "Fade out done");
}

void setup() {
  analogWriteResolution(12);
  pinMode(tipPin, OUTPUT);
  digitalWrite(tipPin, LOW);
  dotstar.begin();
  dotstar.setBrightness(30);
  dotstar.setPixelColor(0, 255, 0, 0);
  dotstar.show();
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.begin(115200);
  delay(2000);
  Serial.println("Booted");
}

void loop() {
  bool reading = digitalRead(buttonPin);

  if (reading != lastReading) {
    lastDebounceTime = millis();
  }
  lastReading = reading;

  if ((millis() - lastDebounceTime) > debounceMs) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        Serial.println("Button pressed");
        if (lightOn) {
          fade(FADE_OUT, fadeDurationMs);
          lightOn = false;
        } else {
          fade(FADE_IN, fadeDurationMs);
          lightOn = true;
          turnOffAt = millis() + onDurationMs;
        }
      }
    }
  }

  if (lightOn && millis() >= turnOffAt) {
    fade(FADE_OUT, fadeDurationMs);
    lightOn = false;
  }
}
