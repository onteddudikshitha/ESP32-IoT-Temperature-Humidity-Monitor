# ESP32 IoT Temperature and Humidity Monitoring System

# Project Overview
   * This project is an IoT-based temperature and humidity monitoring system using an ESP32 and           DHT22 sensor. It collects environmental readings and sends them through Wi-Fi using MQTT to the      Adafruit IO cloud dashboard.
   * The system also includes offline data buffering and automatic Wi-Fi and MQTT reconnection logic.
# Components Used
 - ESP32
 - DHT22 Temperature and Humidity Sensor
 - LED
 - 1 kΩ Resistor
 - Wokwi Simulator
# Technologies and Libraries
 - Arduino C++
 - Wi-Fi
 - MQTT
 - Adafruit IO
 - DHT Sensor Library
 - Adafruit Unified Sensor
 - PubSubClient
# Pin Connections
 Component                            ESP32 Pin 
1.DHT22 DATA                          GPIO 15 
2. DHT22 VCC                          3.3V 
3. DHT22 GND                          GND 
4. LED                                GPIO 18 
5. LED other terminal                 GND through resistor 
# Features
 - Real-time temperature monitoring
 - Real-time humidity monitoring
 - Wi-Fi connectivity
 - MQTT communication with Adafruit IO
 - Cloud dashboard for monitoring readings
 - Offline data buffering in RAM
 - Automatic Wi-Fi reconnection
 - Automatic MQTT reconnection
 - LED indication when temperature reaches 30°C or above
 - Non-blocking timing using millis()
# System Architecture
 * DHT22 Sensor → ESP32 → Wi-Fi → MQTT → Adafruit IO → Dashboard
# Offline Data Handling
    * When the MQTT connection is unavailable, sensor readings are stored temporarily in an in-           memory buffer. Once the connection is restored, the stored readings are published to Adafruit IO.
Note: Buffered data is stored in RAM and will be lost if the ESP32 restarts or loses power.
# Configuration
1. Open `secrets.example.h`.
2. Create a copy named `secrets.h`.
3. Enter your own Wi-Fi and Adafruit IO credentials in `secrets.h`.
4. Upload or run the project.
Never upload your actual `secrets.h` file or share your Adafruit IO key.
# Dashboard
  * The Adafruit IO dashboard displays temperature and humidity readings using gauge widgets.
# Simulation
 * Developed and tested using the Wokwi ESP32 simulator.
# Future Improvements
 - Persistent offline data storage
 - Improved MQTT security using certificate verification
 - Mobile-friendly monitoring
 - Additional environmental sensors
#Project link:[https://wokwi.com/projects/483675043424093185]
