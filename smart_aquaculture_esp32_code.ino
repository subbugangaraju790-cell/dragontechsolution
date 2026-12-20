#include <WiFi.h>
#include <ThingSpeak.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ======================================
// DRAGON AQUACULTURE
// ======================================

// WiFi credentials
const char* WIFI_SSID = "Motorola edge 40";
const char* WIFI_PASSWORD = "12345678";

// ThingSpeak
unsigned long CHANNEL_ID = 3613220;
const char* WRITE_API_KEY = "5KJUDHJ1CFPHST31";

WiFiClient client;

// ======================================
// PIN CONFIGURATION
// ======================================

#define DO_PIN       34
#define PH_PIN       35
#define TURB_PIN     32
#define TEMP_PIN      4
#define RELAY_PIN    26
#define BUZZER_PIN   27

// Change these if your relay is active HIGH
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

#define BUZZER_ON  HIGH
#define BUZZER_OFF LOW

// ======================================
// OLED CONFIGURATION
// ======================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1
);

bool oledOK = false;

// ======================================
// TEMPERATURE SENSOR
// ======================================

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);

// ======================================
// DO SENSOR CALIBRATION
// Reference algorithm settings
// ======================================

#define CAL1_V 1455
#define CAL1_T 25

const uint16_t DO_Table[41] = {
  14460,14220,13820,13440,13090,
  12740,12420,12110,11810,11530,
  11260,11010,10770,10530,10300,
  10080,9860,9660,9460,9270,
  9080,8900,8730,8570,8410,
  8250,8110,7960,7820,7690,
  7560,7430,7300,7180,7070,
  6950,6840,6730,6630,6530,
  6410
};

// ======================================
// SENSOR CALIBRATION
// Example values - calibrate before use
// ======================================

const float PH_SLOPE = -5.70f;
const float PH_OFFSET = 21.34f;

const float TURBIDITY_SLOPE = 100.0f;
const float TURBIDITY_OFFSET = 0.0f;

// ======================================
// AERATOR CONTROL
// ======================================

const float DO_ON_LIMIT = 4.0f;
const float DO_OFF_LIMIT = 5.0f;

bool aeratorState = false;
bool firstDOProcessed = false;

// ======================================
// SENSOR VARIABLES
// ======================================

float doVoltage = 0;
float phVoltage = 0;
float turbVoltage = 0;

float doValue = -1;
float phValue = -1;
float turbidity = -1;
float temperature = -1;

bool doValid = false;
bool phValid = false;
bool turbValid = false;
bool tempValid = false;

// ======================================
// TIMERS
// ======================================

unsigned long lastSample = 0;
unsigned long lastUpload = 0;

const unsigned long SAMPLE_INTERVAL = 1000;
const unsigned long UPLOAD_INTERVAL = 20000;

// ======================================
// ANALOG VOLTAGE READING
// ======================================

float readVoltage(int pin) {

  uint32_t total = 0;

  for (int i = 0; i < 30; i++) {
    total += analogReadMilliVolts(pin);
    delay(3);
  }

  return ((float)total / 30.0f) / 1000.0f;
}

// ======================================
// DO SENSOR CALCULATION
// ======================================

uint16_t readDO(
  uint32_t voltage_mv,
  uint8_t temperature_c
) {

  int32_t saturation =
    (int32_t)CAL1_V +
    35 * ((int32_t)temperature_c - CAL1_T);

  if (saturation <= 0) return 0;

  uint32_t result =
    voltage_mv * (uint32_t)DO_Table[temperature_c]
    / (uint32_t)saturation;

  if (result > 65535) return 65535;

  return (uint16_t)result;
}

// ======================================
// pH CALCULATION
// ======================================

float calculatePH(float voltage) {
  return PH_SLOPE * voltage + PH_OFFSET;
}

// ======================================
// TURBIDITY CALCULATION
// ======================================

float calculateTurbidity(float voltage) {
  return TURBIDITY_SLOPE * voltage +
         TURBIDITY_OFFSET;
}

// ======================================
// READ ALL SENSORS
// ======================================

void readAllSensors() {

  doVoltage = readVoltage(DO_PIN);
  phVoltage = readVoltage(PH_PIN);
  turbVoltage = readVoltage(TURB_PIN);

  // Temperature
  tempSensor.requestTemperatures();

  float temp = tempSensor.getTempCByIndex(0);

  tempValid =
    temp != DEVICE_DISCONNECTED_C &&
    temp >= 0.0f &&
    temp <= 40.0f;

  temperature = tempValid ? temp : -1.0f;

  // DO sensor
  doValid = false;
  doValue = -1.0f;

  if (tempValid &&
      doVoltage > 0.05f &&
      doVoltage < 3.25f) {

    uint8_t tempIndex =
      (uint8_t)(temperature + 0.5f);

    if (tempIndex > 40) tempIndex = 40;

    uint32_t mv =
      (uint32_t)(doVoltage * 1000.0f + 0.5f);

    uint16_t rawDO = readDO(mv, tempIndex);

    doValue = (float)rawDO / 1000.0f;

    doValid =
      doValue >= 0.0f &&
      doValue <= 20.0f;
  }

  // pH
  phValue = calculatePH(phVoltage);

  phValid =
    phVoltage > 0.05f &&
    phVoltage < 3.25f &&
    phValue >= 0.0f &&
    phValue <= 14.0f;

  // Turbidity
  turbidity = calculateTurbidity(turbVoltage);

  turbValid =
    turbVoltage > 0.05f &&
    turbVoltage < 3.25f;
}

// ======================================
// RELAY INITIALIZATION
// ======================================

void setupRelay() {

  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);

  aeratorState = false;
  firstDOProcessed = false;

  digitalWrite(RELAY_PIN, RELAY_OFF);
}

// ======================================
// AERATOR CONTROL
// ======================================

void controlAerator() {

  if (!doValid) {

    // Sensor fault: precautionary aeration
    aeratorState = true;

  }
  else if (doValue < DO_ON_LIMIT) {

    aeratorState = true;

  }
  else if (doValue > DO_OFF_LIMIT) {

    aeratorState = false;

  }
  // Between 4 and 5, retain previous state

  firstDOProcessed = true;

  digitalWrite(
    RELAY_PIN,
    aeratorState ? RELAY_ON : RELAY_OFF
  );

  if (!doValid || doValue < DO_ON_LIMIT) {
    digitalWrite(BUZZER_PIN, BUZZER_ON);
  }
  else {
    digitalWrite(BUZZER_PIN, BUZZER_OFF);
  }
}

// ======================================
// OLED DISPLAY
// ======================================

void updateOLED() {

  if (!oledOK) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("DRAGON AQUACULTURE");

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 13);
  display.print("DO: ");

  if (doValid) {
    display.print(doValue, 2);
    display.println(" mg/L");
  } else {
    display.println("FAULT");
  }

  display.setCursor(0, 24);
  display.print("pH: ");

  if (phValid) display.println(phValue, 2);
  else display.println("FAULT");

  display.setCursor(0, 35);
  display.print("Temp: ");

  if (tempValid) {
    display.print(temperature, 1);
    display.println(" C");
  } else {
    display.println("FAULT");
  }

  display.setCursor(0, 46);
  display.print("Turb: ");

  if (turbValid) display.println(turbidity, 1);
  else display.println("FAULT");

  display.setCursor(0, 57);
  display.print("Aerator: ");
  display.println(aeratorState ? "ON" : "OFF");

  display.display();
}

// ======================================
// WIFI CONNECTION
// ======================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting WiFi");

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {

    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("\nWiFi Connected");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

  } else {

    Serial.println("\nWiFi Connection Failed");
  }
}

// ======================================
// THINGSPEAK UPLOAD
// ======================================

void uploadThingSpeak() {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected");
    WiFi.reconnect();
    return;
  }

  float field1 = doValid ? doValue : -1.0f;
  float field2 = phValid ? phValue : -1.0f;
  float field3 = tempValid ? temperature : -1.0f;
  float field4 = turbValid ? turbidity : -1.0f;
  float field5 = aeratorState ? 1.0f : 0.0f;

  ThingSpeak.setField((unsigned int)1, field1);
  ThingSpeak.setField((unsigned int)2, field2);
  ThingSpeak.setField((unsigned int)3, field3);
  ThingSpeak.setField((unsigned int)4, field4);
  ThingSpeak.setField((unsigned int)5, field5);

  int response = ThingSpeak.writeFields(
    CHANNEL_ID,
    WRITE_API_KEY
  );

  if (response == 200) {
    Serial.println("ThingSpeak upload successful");
  } else {
    Serial.print("ThingSpeak error: ");
    Serial.println(response);
  }
}

// ======================================
// SERIAL MONITOR
// ======================================

void printReadings() {

  Serial.println();
  Serial.println("===== DRAGON AQUACULTURE =====");

  Serial.print("DO Voltage: ");
  Serial.print(doVoltage, 3);
  Serial.println(" V");

  Serial.print("DO: ");

  if (doValid) {
    Serial.print(doValue, 3);
    Serial.println(" mg/L");
  } else {
    Serial.println("FAULT");
  }

  Serial.print("pH: ");
  if (phValid) Serial.println(phValue, 2);
  else Serial.println("FAULT");

  Serial.print("Temperature: ");
  if (tempValid) {
    Serial.print(temperature, 2);
    Serial.println(" C");
  } else {
    Serial.println("FAULT");
  }

  Serial.print("Turbidity: ");
  if (turbValid) Serial.println(turbidity, 2);
  else Serial.println("FAULT");

  Serial.print("Aerator: ");
  Serial.println(aeratorState ? "ON" : "OFF");

  Serial.println("==============================");
}

// ======================================
// SETUP
// ======================================

void setup() {

  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_OFF);

  setupRelay();

  analogReadResolution(12);

  analogSetPinAttenuation(DO_PIN, ADC_11db);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  analogSetPinAttenuation(TURB_PIN, ADC_11db);

  tempSensor.begin();

  Wire.begin(21, 22);

  oledOK = display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDRESS
  );

  if (oledOK) {

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);

    display.println("DRAGON AQUACULTURE");
    display.println("System Starting...");
    display.display();

  } else {

    Serial.println("OLED not detected");
  }

  connectWiFi();

  ThingSpeak.begin(client);

  Serial.println("System Ready");
}

// ======================================
// MAIN LOOP
// ======================================

void loop() {

  if (millis() - lastSample >= SAMPLE_INTERVAL) {

    lastSample = millis();

    readAllSensors();

    controlAerator();

    updateOLED();

    printReadings();
  }

  if (millis() - lastUpload >= UPLOAD_INTERVAL) {

    lastUpload = millis();

    uploadThingSpeak();
  }

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
  }
}
