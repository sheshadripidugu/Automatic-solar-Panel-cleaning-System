
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <LiquidCrystal_I2C.h>

// ---------------- PIN CONFIGURATION ----------------

#define ENA 5
#define IN1 8
#define IN2 7

#define LS1 2
#define LS2 3

#define RAIN_SENSOR 4
#define LDR_SENSOR A0

// ---------------- SETTINGS ----------------

#define MOTOR_SPEED 220
#define DEBOUNCE 40

#define POWER_THRESHOLD 2500.0
#define REQUIRED_LOW_READINGS 5

#define SAMPLE_INTERVAL 1000UL
#define RECHECK_INTERVAL 10000UL
// ---------------- OBJECTS ----------------

Adafruit_INA219 ina219;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- SYSTEM VARIABLES ----------------

enum State {
  MONITORING,
  MOVING_TO_LS2,
  MOVING_TO_LS1
};

State systemState = MONITORING;

bool rainPaused = false;

int lowPowerCount = 0;

unsigned long nextSampleTime = 0;

// ---------------- LCD FUNCTIONS ----------------

void showStatus(const char *line1, const char *line2) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// ---------------- MOTOR FUNCTIONS ----------------

void motorStop() {
  analogWrite(ENA, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

void motorForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  analogWrite(ENA, MOTOR_SPEED);
}

void motorReverse() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  analogWrite(ENA, MOTOR_SPEED);
}

// ---------------- SENSOR FUNCTIONS ----------------

bool isPressed(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(DEBOUNCE);
    return digitalRead(pin) == LOW;
  }

  return false;
}

bool isRainDetected() {
  return digitalRead(RAIN_SENSOR) == LOW;
}

// LDR DIGITAL OUTPUT
// LOW = BRIGHT LIGHT
// HIGH = DARK / LOW LIGHT

bool isSufficientLight() {
  return digitalRead(LDR_SENSOR) == LOW;
}

// ---------------- CLEANING FUNCTIONS ----------------

void resumeMotor() {

  if (systemState == MOVING_TO_LS2) {

    motorForward();

    Serial.println("MOVING TOWARDS LS2");

    showStatus("CLEANING ACTIVE", "MOVING TO LS2");
  }

  else if (systemState == MOVING_TO_LS1) {

    motorReverse();

    Serial.println("MOVING TOWARDS LS1");

    showStatus("CLEANING ACTIVE", "MOVING TO LS1");
  }
}

void startCleaning() {

  Serial.println("DUST SUSPECTED");
  Serial.println("STARTING CLEANING");

  systemState = MOVING_TO_LS2;

  resumeMotor();
}

void completeCleaning() {

  motorStop();

  systemState = MONITORING;

  lowPowerCount = 0;

  nextSampleTime = millis() + RECHECK_INTERVAL;

  Serial.println("CLEANING COMPLETED");
  Serial.println("MOTOR STOPPED");
  Serial.println("RECHECKING AFTER 30 SECONDS");

  showStatus("CLEANING DONE", "RECHECK IN 30 SEC");
}

// ---------------- SENSOR MONITORING ----------------

void monitorPanelPower() {

  // INA219 READINGS

  float busVoltage = ina219.getBusVoltage_V();

  float shuntVoltage = ina219.getShuntVoltage_mV();

  float current_mA = ina219.getCurrent_mA();

  float loadVoltage = busVoltage + (shuntVoltage / 1000.0);

  float power_mW = loadVoltage * current_mA;

  // LDR DIGITAL READING

  int ldrState = digitalRead(LDR_SENSOR);

  bool sufficientLight = (ldrState == LOW);

  // SERIAL MONITOR

  Serial.println("----------------------------");

  Serial.print("Voltage: ");
  Serial.print(loadVoltage, 2);
  Serial.println(" V");

  Serial.print("Current: ");
  Serial.print(current_mA, 2);
  Serial.println(" mA");

  Serial.print("Power: ");
  Serial.print(power_mW, 2);
  Serial.println(" mW");

  Serial.print("LDR DO: ");
  Serial.println(ldrState);

  Serial.print("Light Condition: ");

  if (sufficientLight) {
    Serial.println("HIGH LIGHT");
  }
  else {
    Serial.println("LOW LIGHT / CLOUDY");
  }

  // LCD READINGS

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("P:");
  lcd.print(power_mW, 0);
  lcd.print("mW");

  lcd.setCursor(0, 1);
  lcd.print("LDR:");
  lcd.print(ldrState);

  // ---------------- FINAL DECISION LOGIC ----------------

  // CONDITION 1: NO RAIN
  // Already checked in loop() before this function.

  // CONDITION 2: LOW SOLAR POWER
  // CONDITION 3: HIGH AMBIENT LIGHT

  if (power_mW <= POWER_THRESHOLD && sufficientLight) {

    lowPowerCount++;

    Serial.println("LOW POWER + HIGH LIGHT");
    Serial.println("DUST SUSPECTED");

    Serial.print("CONFIRMATION COUNT: ");
    Serial.println(lowPowerCount);

    showStatus("DUST SUSPECTED", "CHECKING...");

  }

  else {

    lowPowerCount = 0;

    if (power_mW <= POWER_THRESHOLD && !sufficientLight) {

      Serial.println("CLOUDY CONDITION");
      Serial.println("CLEANING NOT REQUIRED");

      showStatus("CLOUDY WEATHER", "NO CLEANING");

    }

    else {

      Serial.println("PANEL POWER NORMAL");

      showStatus("POWER NORMAL", "MONITORING");
    }
  }

  // START CLEANING AFTER 5 QUALIFYING READINGS

  if (lowPowerCount >= REQUIRED_LOW_READINGS) {

    lowPowerCount = 0;

    startCleaning();
  }
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(9600);

  Wire.begin();

  lcd.init();
  lcd.backlight();

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(LS1, INPUT_PULLUP);
  pinMode(LS2, INPUT_PULLUP);

  pinMode(RAIN_SENSOR, INPUT);

  pinMode(LDR_SENSOR, INPUT);

  motorStop();

  showStatus("SOLAR CLEANER", "INITIALIZING...");

  Serial.println("SOLAR PANEL CLEANING SYSTEM");

  // INA219 INITIALIZATION

  if (!ina219.begin()) {

    Serial.println("INA219 NOT FOUND");

    showStatus("INA219 ERROR", "CHECK SENSOR");

    motorStop();

    while (1) {
      delay(100);
    }
  }

  Serial.println("INA219 INITIALIZED");

  delay(3000);

  Serial.println("CHECKING RAIN SENSOR");

  if (isRainDetected()) {

    rainPaused = true;

    motorStop();

    Serial.println("RAIN DETECTED AT STARTUP");

    showStatus("RAIN DETECTED", "MOTOR STOPPED");
  }

  else {

    Serial.println("NO RAIN DETECTED");

    showStatus("SYSTEM READY", "MONITORING");
  }

  nextSampleTime = millis() + SAMPLE_INTERVAL;
}

// ---------------- MAIN LOOP ----------------

void loop() {

  // RAIN PROTECTION

  if (isRainDetected()) {

    if (!rainPaused) {

      motorStop();

      rainPaused = true;

      Serial.println("RAIN DETECTED!");
      Serial.println("MOTOR STOPPED");

      showStatus("RAIN DETECTED", "MOTOR STOPPED");
    }

    return;
  }

  // RESUME AFTER RAIN CLEARS

  if (rainPaused) {

    rainPaused = false;

    Serial.println("RAIN CLEARED");

    if (systemState == MOVING_TO_LS2 &&
        isPressed(LS2)) {

      motorStop();

      systemState = MOVING_TO_LS1;
    }

    else if (systemState == MOVING_TO_LS1 &&
             isPressed(LS1)) {

      completeCleaning();
    }

    if (systemState != MONITORING) {

      Serial.println("RESUMING CLEANING");

      resumeMotor();
    }

    else {

      Serial.println("RESUMING POWER MONITORING");

      showStatus("RAIN CLEARED", "MONITORING");

      nextSampleTime = millis() + SAMPLE_INTERVAL;
    }
  }

  // MOTOR MOVEMENT AND LIMIT SWITCHES

  if (systemState == MOVING_TO_LS2) {

    if (isPressed(LS2)) {

      motorStop();

      Serial.println("LS2 PRESSED");

      delay(200);

      systemState = MOVING_TO_LS1;

      Serial.println("REVERSING TOWARDS LS1");

      resumeMotor();
    }
  }

  else if (systemState == MOVING_TO_LS1) {

    if (isPressed(LS1)) {

      Serial.println("LS1 PRESSED");

      completeCleaning();
    }
  }

  // POWER AND LIGHT MONITORING

  if (systemState == MONITORING) {

    if ((long)(millis() - nextSampleTime) >= 0) {

      monitorPanelPower();

      nextSampleTime = millis() + SAMPLE_INTERVAL;
    }
  }
}
