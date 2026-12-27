#include <math.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define LCD_SDA 21
#define LCD_SCL 22
#define PIN_NTC 34
#define PIN_POT 32
#define LED_MERAH 33
#define LED_KUNING 25
#define LED_HIJAU 26
#define BUZZER 27
#define WINDOW 10

LiquidCrystal_I2C lcd(0x27, 16, 2);

const float BETA = 3950;
const float BATTERY_MIN = 3.0;
const float BATTERY_MAX = 4.2;
const float BATTERY_LOW = 3.3;       // masuk mode hemat
const float BATTERY_RECOVER = 3.4;   // keluar mode hemat

// MODIFIKASI 1: jadwal {normal, hemat} dalam ms
const unsigned long INT_NTC[2]    = {100, 500};
const unsigned long INT_LCD[2]    = {500, 3000};
const unsigned long INT_SERIAL[2] = {2000, 5000};
const unsigned long INT_BATTERY = 2000;
const unsigned long INT_CONTROL = 100;

unsigned long tNTC, tBattery, tControl, tLCD, tSerial;

float samples[WINDOW];
int sampleIndex = 0, sampleCount = 0;
float temperature = 0;
float batteryVoltage = 0;
int batteryPercent = 0;
bool lowBattery = false;
bool sensorError = false;
bool buzzerOn = false;

bool timer(unsigned long &previous, unsigned long interval) {
  if (millis() - previous >= interval) {
    previous = millis();
    return true;
  }
  return false;
}

const char* statusSuhu() {
  if (sensorError) return "ERROR";
  if (temperature >= 40) return "BAHAYA";
  if (temperature > 30) return "WASPADA";
  return "NORMAL";
}

void sampleNTC() {
  int adc = analogRead(PIN_NTC);
  sensorError = (adc <= 0 || adc >= 4095);
  if (sensorError) return;

  samples[sampleIndex] = 1.0 / (log(1.0 / (4095.0 / adc - 1)) / BETA + 1.0 / 298.15) - 273.15;
  sampleIndex = (sampleIndex + 1) % WINDOW;
  if (sampleCount < WINDOW) sampleCount++;

  float total = 0;
  for (int i = 0; i < sampleCount; i++) total += samples[i];
  temperature = total / sampleCount;
}

void readBattery() {
  batteryVoltage = analogRead(PIN_POT) / 4095.0 * BATTERY_MAX;
  batteryPercent = constrain((int)((batteryVoltage - BATTERY_MIN) / (BATTERY_MAX - BATTERY_MIN) * 100), 0, 100);

  bool before = lowBattery;
  if (batteryVoltage < BATTERY_LOW) lowBattery = true;
  else if (batteryVoltage >= BATTERY_RECOVER) lowBattery = false;

  if (lowBattery != before) {
    if (lowBattery) lcd.noBacklight();
    else lcd.backlight();
  }
}

void setBuzzer(bool on) {
  if (on == buzzerOn) return;
  buzzerOn = on;
  if (on) tone(BUZZER, 1000);
  else noTone(BUZZER);
}

void controlOutput() {
  bool danger = !sensorError && temperature >= 40;
  bool warning = !sensorError && temperature > 30 && !danger;
  bool normal = !sensorError && !danger && !warning;

  // MODIFIKASI 2: saat hemat, hanya alarm bahaya yang tetap aktif (berkedip)
  bool blink = millis() % 1000 < 200;

  digitalWrite(LED_HIJAU, !lowBattery && normal);
  digitalWrite(LED_KUNING, !lowBattery && warning);
  digitalWrite(LED_MERAH, danger && (!lowBattery || blink));
  setBuzzer(danger && (!lowBattery || blink));
}

void printRow(int row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(line);
}

void updateLCD() {
  char a[24], b[24];
  if (lowBattery) {
    snprintf(a, sizeof(a), "LOW BATT %d%%", batteryPercent);
    snprintf(b, sizeof(b), "T:%.1fC %s", temperature, statusSuhu());
  } else {
    snprintf(a, sizeof(a), "Temp: %.1f C", temperature);
    snprintf(b, sizeof(b), "%s B:%d%%", statusSuhu(), batteryPercent);
  }
  printRow(0, a);
  printRow(1, b);
}

void taskSerial() {
  Serial.printf("Mode: %s | Suhu: %.1f C (%s) | Baterai: %.2f V (%d%%)\n",
                lowBattery ? "HEMAT" : "NORMAL", temperature, statusSuhu(),
                batteryVoltage, batteryPercent);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_NTC, ADC_11db);
  analogSetPinAttenuation(PIN_POT, ADC_11db);

  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();

  sampleNTC();
  readBattery();
}

void loop() {
  int mode = lowBattery ? 1 : 0;

  if (timer(tNTC, INT_NTC[mode])) sampleNTC();
  if (timer(tBattery, INT_BATTERY)) readBattery();
  if (timer(tControl, INT_CONTROL)) controlOutput();
  if (timer(tLCD, INT_LCD[mode])) updateLCD();
  if (timer(tSerial, INT_SERIAL[mode])) taskSerial();
}
