# 🐉 DRAGON AQUACULTURE

## IoT-Based Aquaculture Smart Monitoring System with Automatic Aerator Control

### 📌 Project Overview

DRAGON AQUACULTURE is an IoT-based smart pond monitoring prototype designed to help fish and shrimp farmers monitor water quality.

The system uses an ESP32 and sensors to measure dissolved oxygen (DO), pH, water temperature, and turbidity. It displays readings on an OLED, uploads data to ThingSpeak, and controls an aerator through a relay based on DO readings.

### 🎯 Objectives

- Monitor pond water quality.
- Measure DO, pH, temperature, and turbidity.
- Control an aerator automatically using DO readings.
- Display sensor values on an OLED.
- Upload readings to ThingSpeak for remote monitoring.
- Alert users when DO readings are low or invalid.

### ⚙️ System Architecture

```text
Water Quality Sensors
        |
        v
      ESP32
        |
        +------> OLED Display
        |
        +------> Relay Module ------> Aerator
        |
        +------> Buzzer Alert
        |
        v
   Wi-Fi Connection
        |
        v
   ThingSpeak Cloud
        |
        v
   Remote Monitoring
```

### 🔧 Hardware Components

| Component | Quantity |
|---|---:|
| ESP32 DevKit | 1 |
| Analog DO sensor | 1 |
| pH sensor module | 1 |
| Turbidity sensor | 1 |
| DS18B20 temperature sensor | 1 |
| 0.96-inch OLED display | 1 |
| Relay module | 1 |
| Buzzer | 1 |
| Aerator / air pump | 1 |
| Connecting wires | As required |
| Power supply | As required |

### 🔌 ESP32 Pin Connections

| Component | ESP32 GPIO |
|---|---|
| DO sensor OUT | GPIO 34 |
| pH sensor OUT | GPIO 35 |
| Turbidity sensor OUT | GPIO 32 |
| DS18B20 DATA | GPIO 4 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 22 |
| Relay IN | GPIO 26 |
| Buzzer + | GPIO 27 |

**Wiring notes:**
- Connect a 4.7 kΩ pull-up resistor between DS18B20 DATA and 3.3 V.
- Connect sensor grounds and ESP32 ground appropriately.
- ESP32 GPIO pins are not 5 V tolerant. Ensure each analog sensor output is no higher than 3.3 V before connecting it to an ESP32 ADC pin.

### 🧠 Automatic Aerator Control

The example firmware uses hysteresis:

| DO Reading | Aerator Action |
|---|---|
| Below 4.0 mg/L | ON |
| From 4.0 to 5.0 mg/L | Keep previous state |
| Above 5.0 mg/L | OFF |
| Invalid DO reading | Precautionary ON and buzzer |

These are prototype demonstration thresholds, not universal recommendations. Select operating limits for the farm's species and conditions with appropriate aquaculture guidance.

### ☁️ ThingSpeak Cloud Integration

The firmware is configured to send data to a ThingSpeak channel. Set your own channel credentials in the private configuration section of the code.

| ThingSpeak Field | Parameter |
|---|---|
| Field 1 | Dissolved Oxygen (mg/L) |
| Field 2 | pH |
| Field 3 | Temperature (°C) |
| Field 4 | Turbidity sensor estimate |
| Field 5 | Aerator status (1 = ON, 0 = OFF) |

The example firmware uploads approximately every 20 seconds.

### 💻 Software Requirements

- Arduino IDE
- ESP32 board package
- ThingSpeak library
- OneWire library
- DallasTemperature library
- Adafruit GFX library
- Adafruit SSD1306 library

### 📚 Installation

1. Install Arduino IDE.
2. Install the ESP32 board package.
3. Install all required libraries listed above.
4. Connect the ESP32 to your computer.
5. Open the project `.ino` file.
6. Enter your Wi-Fi name and password in your local code configuration.
7. Enter your ThingSpeak Channel ID and Write API Key.
8. Select **ESP32 Dev Module** and the correct COM port.
9. Upload the sketch.
10. Open Serial Monitor at **115200 baud**.

### 🔐 Configuration and Secrets

Use placeholders in any code or documentation committed to a public repository:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

unsigned long CHANNEL_ID = YOUR_CHANNEL_ID;
const char* WRITE_API_KEY = "YOUR_WRITE_API_KEY";
```

**Never commit Wi-Fi passwords, ThingSpeak write keys, Telegram bot tokens, or other credentials to GitHub.** Keep secrets in a private local configuration file or environment-specific settings and exclude that file from version control.

### 📊 Expected Results

- Sensor readings shown on the OLED.
- Sensor data uploaded to ThingSpeak when Wi-Fi is available.
- Aerator switched according to the configured DO thresholds.
- Buzzer activated for low or invalid DO readings.
- Remote viewing of the uploaded pond data.

### ⚠️ Calibration and Safety

- Calibrate the DO sensor using the manufacturer's procedure and appropriate reference conditions.
- Calibrate the pH sensor using suitable buffer solutions.
- Do not report turbidity in NTU until the sensor has been calibrated against suitable reference samples.
- Verify temperature readings against a reference thermometer.
- Test relay operation with the aerator disconnected first.
- Use a properly rated, isolated contactor and suitable electrical protection for a mains-powered aerator. Mains wiring should be handled by a qualified electrician.
- Do not rely on an unverified prototype sensor or this firmware as the sole protection for a production pond.

### 🚀 Future Enhancements

- AI-based water-quality trend prediction.
- Multi-pond monitoring dashboard.
- Telegram, SMS, and voice alerts.
- Predictive aerator control.
- Mobile-friendly farmer dashboard.
- Historical data analysis.
- Species-specific water-quality guidance.

### 🌱 Applications

- Fish farming
- Shrimp farming
- Aquaculture ponds
- Smart agriculture
- Water-quality monitoring research and education

### 📄 License

This project is intended for educational, research, and prototype development. Add an open-source license file before allowing public reuse.

---

**DRAGON AQUACULTURE**  
*Smart Monitoring. Better Water Quality. Smarter Aquaculture.*
