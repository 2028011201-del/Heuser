/*
  I2C Smart Room Monitor and Bus Collision Solver
  Board: ESP32 DevKit
  Technology: I2C only

  Four devices share GPIO 21 (SDA) and GPIO 22 (SCL):
  OLED 0x3C, DS1307 RTC 0x68, MPU6050 0x69, LCD1602 0x27.

  The MPU6050 AD0 pin is connected to 3.3V. This changes its address
  from 0x68 to 0x69 and prevents a clash with the DS1307 at 0x68.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#define SDA_PIN 21
#define SCL_PIN 22
#define OLED_ADDRESS 0x3C
#define RTC_ADDRESS 0x68
#define MPU_ADDRESS 0x69
#define LCD_ADDRESS 0x27

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;
RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

bool oledReady = false;
bool mpuReady = false;
bool rtcReady = false;
bool lcdReady = false;

const int GRAPH_TOP = 38;
const int GRAPH_BOTTOM = 62;
const int GRAPH_HEIGHT = GRAPH_BOTTOM - GRAPH_TOP;
float rollHistory[64];
int graphIndex = 0;
unsigned long lastUpdate = 0;
unsigned long lastScan = 0;

void scanI2CBus() {
  Serial.println();
  Serial.println("========== I2C BUS SCAN ==========");
  byte found = 0;

  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    byte error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
      found++;
    }
  }

  Serial.print("Scan complete: ");
  Serial.print(found);
  Serial.println(" device(s) detected.");

  Serial.println("Expected map:");
  Serial.println("  0x27 = LCD1602 I2C");
  Serial.println("  0x3C = SSD1306 OLED");
  Serial.println("  0x68 = DS1307 RTC");
  Serial.println("  0x69 = MPU6050 (AD0 HIGH)");
  Serial.println("==================================");
}

void drawTiltScreen(float roll, float pitch, float temperatureC) {
  if (!oledReady) return;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println("SMART ROOM / I2C");
  oled.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  oled.setCursor(0, 14);
  oled.print("Roll:  ");
  oled.print(roll, 1);
  oled.print(" deg");

  oled.setCursor(0, 24);
  oled.print("Pitch: ");
  oled.print(pitch, 1);
  oled.print(" deg");

  oled.setCursor(91, 14);
  oled.print(temperatureC, 0);
  oled.print("C");

  // Draw a scrolling roll-angle graph.
  oled.drawLine(0, GRAPH_TOP + GRAPH_HEIGHT / 2,
                127, GRAPH_TOP + GRAPH_HEIGHT / 2, SSD1306_WHITE);

  for (int i = 1; i < 64; i++) {
    int previous = (graphIndex + i - 1) % 64;
    int current = (graphIndex + i) % 64;

    int y1 = map((int)constrain(rollHistory[previous], -45, 45),
                 -45, 45, GRAPH_BOTTOM, GRAPH_TOP);
    int y2 = map((int)constrain(rollHistory[current], -45, 45),
                 -45, 45, GRAPH_BOTTOM, GRAPH_TOP);

    oled.drawLine((i - 1) * 2, y1, i * 2, y2, SSD1306_WHITE);
  }

  oled.display();
}

void showClock(DateTime now) {
  if (!lcdReady) return;

  char lineOne[17];
  char lineTwo[17];

  snprintf(lineOne, sizeof(lineOne), "TIME %02d:%02d:%02d",
           now.hour(), now.minute(), now.second());
  snprintf(lineTwo, sizeof(lineTwo), "DATE %02d/%02d/%04d",
           now.day(), now.month(), now.year());

  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(lineOne);

  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(lineTwo);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("SMART ROOM MONITOR");
  Serial.println("Starting ESP32 I2C system...");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000); // Standard-mode I2C for shared devices.

  // Scan before starting the libraries so the address map is visible.
  scanI2CBus();

  oledReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  Serial.println(oledReady ? "OLED 0x3C: READY" : "OLED 0x3C: NOT FOUND");

  // Explicitly use 0x69 because MPU6050 AD0 is wired to 3.3V.
  mpuReady = mpu.begin(MPU_ADDRESS, &Wire);
  if (mpuReady) {
    mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
    mpu.setGyroRange(MPU6050_RANGE_250_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("MPU6050 0x69: READY");
  } else {
    Serial.println("MPU6050 0x69: NOT FOUND - check AD0 and wiring");
  }

  rtcReady = rtc.begin(&Wire);
  if (rtcReady) {
    if (!rtc.isrunning()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      Serial.println("RTC was stopped; set to sketch compile time.");
    }
    Serial.println("DS1307 0x68: READY");
  } else {
    Serial.println("DS1307 0x68: NOT FOUND");
  }

  // LCD1602 uses the I2C backpack at address 0x27.
  Wire.beginTransmission(LCD_ADDRESS);
  lcdReady = (Wire.endTransmission() == 0);
  if (lcdReady) {
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("I2C MONITOR");
    lcd.setCursor(0, 1);
    lcd.print("Starting...");
    Serial.println("LCD1602 0x27: READY");
  } else {
    Serial.println("LCD1602 0x27: NOT FOUND");
  }

  for (int i = 0; i < 64; i++) rollHistory[i] = 0.0;

  if (oledReady) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println("SMART ROOM MONITOR");
    oled.println("I2C scan complete");
    oled.println("4 shared devices");
    oled.display();
  }

  Serial.println();
  Serial.println("System ready. Live readings every 500 ms.");
}

void loop() {
  unsigned long nowMs = millis();

  // Refresh the live tilt display twice per second.
  if (nowMs - lastUpdate >= 500) {
    lastUpdate = nowMs;

    float roll = 0.0;
    float pitch = 0.0;
    float temperatureC = 0.0;

    if (mpuReady) {
      sensors_event_t acceleration;
      sensors_event_t gyro;
      sensors_event_t temperature;
      mpu.getEvent(&acceleration, &gyro, &temperature);

      float ax = acceleration.acceleration.x;
      float ay = acceleration.acceleration.y;
      float az = acceleration.acceleration.z;

      roll = atan2(ay, az) * 180.0 / PI;
      pitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;
      temperatureC = temperature.temperature;

      rollHistory[graphIndex] = roll;
      graphIndex = (graphIndex + 1) % 64;
    }

    if (rtcReady) {
      DateTime currentTime = rtc.now();
      showClock(currentTime);
    }

    drawTiltScreen(roll, pitch, temperatureC);

    Serial.print("Roll: ");
    Serial.print(roll, 2);
    Serial.print(" deg | Pitch: ");
    Serial.print(pitch, 2);
    Serial.print(" deg | IMU temp: ");
    Serial.print(temperatureC, 1);
    Serial.print(" C");

    if (rtcReady) {
      DateTime currentTime = rtc.now();
      Serial.printf(" | RTC: %02d:%02d:%02d",
                    currentTime.hour(),
                    currentTime.minute(),
                    currentTime.second());
    } else {
      Serial.print(" | RTC: unavailable");
    }
    Serial.println();
  }

  // Repeat the I2C scan periodically to show that the bus stays healthy.
  if (nowMs - lastScan >= 15000) {
    lastScan = nowMs;
    scanI2CBus();
  }
}
