#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_INA219.h>
#include <math.h>

#define LDR_PIN 34
#define PIR1_PIN 27
#define PIR2_PIN 26
#define LED_PIN 25
#define BUZZER_PIN 33
#define OLED_SDA 21
#define OLED_SCL 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define PWM_FREQ 5000
#define PWM_RESOLUTION 8
#define DIM_LEVEL 30
#define FULL_LEVEL 100
#define LDR_THRESHOLD 2000
#define LDR_BRIGHT_IS_HIGH true
#define INA219_INTERVAL 250
#define CURRENT_MIN 0.03
#define CURRENT_MAX 0.05
#define FAULT_DELAY 3000
#define STARTUP_DELAY 5000
#define BEEP_ON 150
#define BEEP_OFF 200
#define BEEP_GAP 1000
#define FADE_INTERVAL 10
#define LDR_INTERVAL 100
#define OLED_INTERVAL 200

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_INA219 ina219;

bool oledAvailable = false;
bool inaAvailable = false;
bool isDay = false;
bool motion1 = false;
bool motion2 = false;
bool faultCurrent = false;

int ldrValue = 0;
int brightness = 0;
int targetBrightness = 0;
float voltage = 0.0;
float currentAmp = 0.0;
float powerWatt = 0.0;

unsigned long lastLDRTime = 0;
unsigned long lastFadeTime = 0;
unsigned long lastOLEDTime = 0;
unsigned long lastCurrentTime = 0;
unsigned long faultStartTime = 0;
unsigned long buzzerTime = 0;
unsigned long startupTime = 0;
uint8_t buzzerState = 0;

void setBrightness(int value) {
  brightness = constrain(value, 0, 100);
  int duty = map(brightness, 0, 100, 0, 255);
  ledcWrite(LED_PIN, duty);
}

void setupPWM() {
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcWrite(LED_PIN, 0);
}

void setupBuzzer() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
}

void setupSensors() {
  pinMode(LDR_PIN, INPUT);
  pinMode(PIR1_PIN, INPUT);
  pinMode(PIR2_PIN, INPUT);
}

void setupINA219() {
  inaAvailable = ina219.begin();
  if (inaAvailable) {
    ina219.setCalibration_32V_2A();
    Serial.println("INA219 READY");
  } else {
    Serial.println("INA219 NOT FOUND");
  }
}

void setupOLED() {
  Wire.begin(OLED_SDA, OLED_SCL);
  oledAvailable = display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  if (!oledAvailable) return;

  display.clearDisplay();
  display.display();
}

void readLDR() {
  if (millis() - lastLDRTime < LDR_INTERVAL) return;
  lastLDRTime = millis();
  ldrValue = analogRead(LDR_PIN);
#if LDR_BRIGHT_IS_HIGH
  isDay = ldrValue > LDR_THRESHOLD;
#else
  isDay = ldrValue < LDR_THRESHOLD;
#endif
}

void readPIR() {
  motion1 = digitalRead(PIR1_PIN);
  motion2 = digitalRead(PIR2_PIN);
}

void readINA219() {
  if (!inaAvailable || millis() - lastCurrentTime < INA219_INTERVAL) return;
  lastCurrentTime = millis();

  float busVoltage = ina219.getBusVoltage_V();
  float shuntVoltage = ina219.getShuntVoltage_mV();
  voltage = busVoltage + (shuntVoltage / 1000.0);
  currentAmp = fabs(ina219.getCurrent_mA()) / 1000.0;
  powerWatt = voltage * currentAmp;
}

void updateBrightness() {
  if (isDay) {
    targetBrightness = 0;
  } else if (motion1 || motion2) {
    targetBrightness = FULL_LEVEL;
  } else {
    targetBrightness = DIM_LEVEL;
  }

  if (millis() - lastFadeTime < FADE_INTERVAL) return;
  lastFadeTime = millis();

  if (brightness < targetBrightness) setBrightness(brightness + 1);
  else if (brightness > targetBrightness) setBrightness(brightness - 1);
}

void checkFault() {
  if (!inaAvailable || millis() - startupTime < STARTUP_DELAY) {
    faultStartTime = 0;
    faultCurrent = false;
    return;
  }

  bool lampExpectedOn = brightness >= DIM_LEVEL;
  bool lampExpectedOff = brightness == 0;
  bool currentMissing = lampExpectedOn && currentAmp < CURRENT_MIN;
  bool currentUnexpected = lampExpectedOff && currentAmp > CURRENT_MAX;
  bool abnormal = currentMissing || currentUnexpected;

  if (abnormal) {
    if (faultStartTime == 0) faultStartTime = millis();
    if (millis() - faultStartTime >= FAULT_DELAY) faultCurrent = true;
  } else {
    faultStartTime = 0;
    faultCurrent = false;
  }
}

void buzzerOn() { digitalWrite(BUZZER_PIN, HIGH); }
void buzzerOff() { digitalWrite(BUZZER_PIN, LOW); }

void updateBuzzer() {
  if (!faultCurrent) {
    buzzerOff();
    buzzerState = 0;
    buzzerTime = millis();
    return;
  }

  unsigned long now = millis();
  switch (buzzerState) {
    case 0: buzzerOn(); buzzerState = 1; buzzerTime = now; break;
    case 1:
      if (now - buzzerTime >= BEEP_ON) {
        buzzerOff(); buzzerState = 2; buzzerTime = now;
      }
      break;
    case 2:
      if (now - buzzerTime >= BEEP_OFF) {
        buzzerOn(); buzzerState = 3; buzzerTime = now;
      }
      break;
    case 3:
      if (now - buzzerTime >= BEEP_ON) {
        buzzerOff(); buzzerState = 4; buzzerTime = now;
      }
      break;
    case 4:
      if (now - buzzerTime >= BEEP_GAP) buzzerState = 0;
      break;
  }
}

void drawProgressBar(int x, int y, int w, int h, int value) {
  display.drawRect(x, y, w, h, SSD1306_WHITE);
  int fillWidth = map(constrain(value, 0, 100), 0, 100, 0, w - 2);
  if (fillWidth > 0) {
    display.fillRect(x + 1, y + 1, fillWidth, h - 2, SSD1306_WHITE);
  }
}

void drawDashboard() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);   display.print("VOLT");
  display.setCursor(45, 0);  display.print("ARUS");
  display.setCursor(90, 0);  display.print("DAYA");
  display.setCursor(0, 10);  display.print(voltage, 1);   display.print("V");
  display.setCursor(45, 10); display.print(currentAmp, 2); display.print("A");
  display.setCursor(90, 10); display.print(powerWatt, 1);  display.print("W");

  display.drawLine(0, 21, 127, 21, SSD1306_WHITE);

  display.setCursor(0, 25);  display.print(isDay ? "SIANG" : "MALAM");
  display.setCursor(45, 25); display.print("P1:"); display.print(motion1 ? "ON" : "OFF");
  display.setCursor(90, 25); display.print("P2:"); display.print(motion2 ? "ON" : "OFF");

  display.setCursor(0, 36);  display.print("LDR:"); display.print(ldrValue);
  display.setCursor(68, 36); display.print(faultCurrent ? "FAULT!" : "NORMAL");

  display.drawLine(0, 48, 127, 48, SSD1306_WHITE);

  display.setCursor(0, 54);
  display.print("LED ");
  display.print(brightness);
  display.print("%");
  drawProgressBar(54, 53, 73, 10, brightness);
  display.display();
}

void updateOLED() {
  if (!oledAvailable || millis() - lastOLEDTime < OLED_INTERVAL) return;
  lastOLEDTime = millis();
  drawDashboard();
}

void updateSerial() {
  static unsigned long lastSerialTime = 0;
  if (millis() - lastSerialTime < 1000) return;
  lastSerialTime = millis();

  Serial.println("==============================");
  Serial.printf("LDR ADC: %d\n", ldrValue);
  Serial.printf("PIR1: %s | PIR2: %s\n", motion1 ? "DETECTED" : "CLEAR", motion2 ? "DETECTED" : "CLEAR");
  Serial.printf("BRIGHTNESS: %d%%\n", brightness);
  Serial.printf("VOLTAGE: %.2f V | CURRENT: %.3f A | POWER: %.2f W\n", voltage, currentAmp, powerWatt);
  Serial.printf("FAULT: %s\n", faultCurrent ? "DETECTED" : "NORMAL");
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  setupPWM();
  setupBuzzer();
  setupSensors();
  setupOLED();
  setupINA219();

  lastLDRTime = millis() - LDR_INTERVAL;
  lastCurrentTime = millis() - INA219_INTERVAL;
  startupTime = millis();

  Serial.println("ADAPT-LUX READY");
}

void loop() {
  readLDR();
  readPIR();
  readINA219();
  updateBrightness();
  checkFault();
  updateBuzzer();
  updateOLED();
  updateSerial();
}
