
#include <Arduino.h>

#define buttonPin 4

#define blueLedPin 11
#define redLedPin 13
#define yellowPin 12
#define greenPin 10

#define debounceDelay 50
#define longPress 500

#define WRONG_PASSWORD_DELAY 3000
#define CORRECT_PASSWORD_DELAY 5000

String systemLocker[5] = { "dot", "dot", "tier", "tier", "dot" };
String userLocker[5] = {};

int userLockerIndex = 0;

unsigned long resultStartTime = 0;
unsigned long resultDuration = 0;

bool waitingForReset = false;

bool shortLongPressIdentifier(String &pressType) {
  static int buttonState = LOW;
  static int lastReading = LOW;

  static unsigned long lastDebounceTime = 0;
  static unsigned long pressStartTime = 0;

  int reading = digitalRead(buttonPin);

  if (reading != lastReading) {
    lastDebounceTime = millis();
  }

  bool pressDetected = false;

  if (millis() - lastDebounceTime > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;

      if (buttonState == HIGH) {
        pressStartTime = millis();
      }

      if (buttonState == LOW) {
        unsigned long pressDuration = millis() - pressStartTime;

        pressType = pressDuration >= longPress ? "tier" : "dot";
        pressDetected = true;
      }
    }
  }

  lastReading = reading;

  return pressDetected;
}

void printUserLocker() {
  Serial.print("userLocker: ");

  for (int i = 0; i < 5; i++) {
    Serial.print(userLocker[i]);

    if (i < 4) {
      Serial.print(", ");
    }
  }

  Serial.println();
}

bool compareLockers() {
  for (int i = 0; i < 5; i++) {
    if (userLocker[i] != systemLocker[i]) {
      return false;
    }
  }

  return true;
}

void turnOffAllLeds() {
  digitalWrite(blueLedPin, LOW);
  digitalWrite(redLedPin, LOW);
  digitalWrite(yellowPin, LOW);
  digitalWrite(greenPin, LOW);
}

void resetLocker() {
  userLockerIndex = 0;

  for (int i = 0; i < 5; i++) {
    userLocker[i] = "";
  }

  turnOffAllLeds();

  waitingForReset = false;

  Serial.println("System reset. Enter password again.");
}

void checkLocker() {
  turnOffAllLeds();

  if (compareLockers()) {
    digitalWrite(greenPin, HIGH);

    resultDuration = CORRECT_PASSWORD_DELAY;

    Serial.println("Unlocked");
  } else {
    digitalWrite(redLedPin, HIGH);

    resultDuration = WRONG_PASSWORD_DELAY;

    Serial.println("Still locked");
  }

  resultStartTime = millis();
  waitingForReset = true;
}

void setup() {
  Serial.begin(115200);

  pinMode(buttonPin, INPUT_PULLDOWN);

  pinMode(blueLedPin, OUTPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(yellowPin, OUTPUT);
  pinMode(greenPin, OUTPUT);

  turnOffAllLeds();
}

void loop() {
  if (waitingForReset) {
    if (millis() - resultStartTime >= resultDuration) {
      resetLocker();
    }

    return;
  }

  String pressType;

  if (userLockerIndex < 5 && shortLongPressIdentifier(pressType)) {

    userLocker[userLockerIndex] = pressType;

    turnOffAllLeds();

    if (pressType == "dot") {
      digitalWrite(yellowPin, HIGH);
    } else {
      digitalWrite(blueLedPin, HIGH);
    }

    Serial.println(pressType);

    userLockerIndex++;

    printUserLocker();

    if (userLockerIndex == 5) {
      checkLocker();
    }
  }
}
