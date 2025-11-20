# Aegis-Sentinel---IoT-Fire-Control-application-
Aegis Sentinel is a futuristic, web-based fire alarm monitoring system powered by an ESP32 and Web Bluetooth (BLE).



🛡️ Aegis Sentinel - IoT Fire Control Interface

Aegis Sentinel is a futuristic, web-based fire alarm monitoring system powered by an ESP32 and Web Bluetooth (BLE). It features a Sci-Fi inspired Progressive Web App (PWA) dashboard that allows for real-time monitoring, historical data analysis, and remote system control without requiring a Wi-Fi connection.


🌟 Key Features

Real-Time Monitoring: Live visualization of temperature data and flame detection status.

Web Bluetooth (BLE): Connects directly to the ESP32 from Chrome/Edge on PC or Android without needing a Wi-Fi router.

Sci-Fi Dashboard: A glassmorphism-styled interface with animated alerts, charts, and logs.

Remote Control: Silence alarms, reset the system, or run tests directly from the web app.

Data Persistence: Tracks historical temperature data and event logs in the browser session.

PWA Support: Can be installed as a native app on supported devices.

Efficient Firmware: Built using NimBLE-Arduino 2.x for low-latency, stable BLE connections.

🛠️ Hardware Requirements
Component	ESP32 Pin	Description
ESP32 Dev Board	-	The brain of the operation.
Flame Sensor	GPIO 34	IR Flame detector (Digital Output).
Temp Sensor	GPIO 35	Analog (LM35) or Digital (DHT11).
Buzzer	GPIO 25	Active buzzer for audible alarms.
Status LED	GPIO 26	Visual alarm indicator.
Onboard LED	GPIO 2	Indicates BLE connection status.
🔌 Firmware Installation (ESP32)
Prerequisites

Arduino IDE or PlatformIO.

ESP32 Board Manager installed.

Library: NimBLE-Arduino by h2zero (Version 2.x or higher).

Setup Steps

Open the .ino file in Arduino IDE.

Install the required library via Library Manager:

Search for NimBLE-Arduino and install.

Configuration:
At the top of the sketch, configure your sensors:

code
C++
download
content_copy
expand_less
#define USE_FLAME_SENSOR true
#define USE_LM35         false // Set true if using LM35
#define USE_DHT11        false // Set true if using DHT11

Select your ESP32 board and Port.

Upload the code.

💻 Web Interface Setup
Running Locally

Save the HTML file as index.html.

Because the app uses Web Bluetooth, it requires a secure context. You must run it via HTTPS or Localhost.

VS Code: Use the "Live Server" extension.

Python: Run python -m http.server in the file directory and open http://localhost:8000.

Browser Compatibility

Google Chrome / MS Edge / Opera: Full support (Desktop & Android).

iOS (iPhone/iPad): Requires "Bluefy" Web BLE browser (Safari does not support Web BLE yet).

Firefox: Not supported.

📱 How to Use

Power Up: Turn on the ESP32. The Onboard LED (GPIO 2) will be off, indicating it is advertising.

Open App: Open the web interface in your browser.

Connect:

Click the Settings (Gear icon).

Click BLUETOOTH.

Select "Aegis Sentinel" from the device list and click Pair.

Monitor:

The status will change to SAFE (Green).

Temperature and Flame status will update in real-time.

Control:

Silence: Mutes the buzzer while keeping the visual alert.

Reset: Clears the alarm state (if sensors are back to normal).

Test: Triggers a temporary alarm to verify the buzzer/LED.

Threshold: Use the slider in the settings panel to change the trigger temperature dynamically.

📡 BLE UUID Reference

If you want to build your own client, here are the UUIDs used:

Service UUID: 4fafc201-1fb5-459e-8fcc-c5c9c331914b

Sensor Data (Notify): beb5483e-36e1-4688-b7f5-ea07361b26a8

Format: 5 Bytes (4 bytes Float [Temp] + 1 byte Uint8 [Flame Bool])

Command (Write): 8687353f-45d6-4357-92a3-7c73797669a8

Commands: SILENCE, RESET, TEST:5, SETTH:60

📄 License

This project is open-source and available under the MIT License.

Developed by Sadeepa Lakshan © 2025
