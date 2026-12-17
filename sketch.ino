
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "secrets.h"

// Pin configuration
#define DHT_PIN 15
#define DHT_TYPE DHT22
#define LED_PIN 18

// Adafruit IO MQTT settings
const char* MQTT_SERVER = "io.adafruit.com";
const int MQTT_PORT = 8883;

// Sensor configuration
DHT dht(DHT_PIN, DHT_TYPE);

WiFiClientSecure secureClient;
PubSubClient mqtt(secureClient);

// Timing intervals
unsigned long previousSensorMillis = 0;
unsigned long previousWiFiMillis = 0;
unsigned long previousMQTTMillis = 0;
unsigned long previousPublishMillis = 0;

const unsigned long sensorInterval = 5000;
const unsigned long wifiRetryInterval = 10000;
const unsigned long mqttRetryInterval = 5000;
const unsigned long publishInterval = 250;

// Offline data buffer
struct SensorMessage {
  char topic[96];
  char payload[16];
};

const int BUFFER_SIZE = 40;

SensorMessage messageBuffer[BUFFER_SIZE];

int bufferHead = 0;
int bufferTail = 0;
int bufferCount = 0;

unsigned long droppedMessages = 0;

// Add a message to the buffer
void addToBuffer(const char* topic, const char* payload) {

  // If full, remove the oldest message
  if (bufferCount == BUFFER_SIZE) {
    bufferHead = (bufferHead + 1) % BUFFER_SIZE;
    bufferCount--;
    droppedMessages++;
  }

  strcpy(messageBuffer[bufferTail].topic, topic);
  strcpy(messageBuffer[bufferTail].payload, payload);

  bufferTail = (bufferTail + 1) % BUFFER_SIZE;
  bufferCount++;

  Serial.print("Message stored. Buffer size: ");
  Serial.println(bufferCount);
}

// Connect to Wi-Fi
void startWiFi() {

  Serial.println("Starting Wi-Fi connection...");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

// Connect to Adafruit IO
void connectMQTT() {

  Serial.println("Connecting to Adafruit IO...");

  if (mqtt.connect("ESP32_Device",
                   AIO_USERNAME,
                   AIO_KEY)) {

    Serial.println("MQTT connected!");

  } else {

    Serial.print("MQTT connection failed. State: ");
    Serial.println(mqtt.state());
  }
}

// Read sensor and store readings
void readSensor() {

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {

    Serial.println("Sensor reading failed!");
    return;
  }

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  // Convert temperature to text
  char tempData[16];
  dtostrf(temperature, 1, 2, tempData);

  // Convert humidity to text
  char humidityData[16];
  dtostrf(humidity, 1, 2, humidityData);

  // Create MQTT topics
  char tempTopic[96];
  char humidityTopic[96];

  snprintf(tempTopic, sizeof(tempTopic),
           "%s/feeds/temperature", AIO_USERNAME);

  snprintf(humidityTopic, sizeof(humidityTopic),
           "%s/feeds/humidity", AIO_USERNAME);

  // Store both readings
  addToBuffer(tempTopic, tempData);
  addToBuffer(humidityTopic, humidityData);

  // LED indication
  digitalWrite(LED_PIN, temperature >= 30 ? HIGH : LOW);

  Serial.println("------------------------");
}

// Publish stored messages
void publishBufferedData() {

  if (!mqtt.connected() || bufferCount == 0) {
    return;
  }

  SensorMessage* message = &messageBuffer[bufferHead];

  bool success = mqtt.publish(
    message->topic,
    message->payload
  );

  if (success) {

    Serial.print("Published: ");
    Serial.println(message->topic);

    // Remove message only after successful publish
    bufferHead = (bufferHead + 1) % BUFFER_SIZE;
    bufferCount--;

    Serial.print("Remaining messages: ");
    Serial.println(bufferCount);

  } else {

    Serial.println("Publish failed. Message retained.");
  }
}

void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);

  dht.begin();

  // TLS encryption for MQTT
  // Certificate verification is disabled for this simulation.
  secureClient.setInsecure();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setSocketTimeout(3);
  mqtt.setKeepAlive(30);

  startWiFi();
}

void loop() {

  unsigned long currentMillis = millis();

  // 1. Wi-Fi connection management
  if (WiFi.status() != WL_CONNECTED) {

    if (mqtt.connected()) {
      mqtt.disconnect();
    }

    if (currentMillis - previousWiFiMillis >= wifiRetryInterval) {

      previousWiFiMillis = currentMillis;

      Serial.println("Wi-Fi disconnected. Reconnecting...");

      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }

  } else {

    // 2. MQTT connection management
    if (!mqtt.connected()) {

      if (currentMillis - previousMQTTMillis >= mqttRetryInterval) {

        previousMQTTMillis = currentMillis;
        connectMQTT();
      }

    } else {

      mqtt.loop();

      // 3. Publish buffered messages
      if (currentMillis - previousPublishMillis >= publishInterval) {

        previousPublishMillis = currentMillis;
        publishBufferedData();
      }
    }
  }

  // 4. Read sensor at regular intervals
  if (currentMillis - previousSensorMillis >= sensorInterval) {

    previousSensorMillis = currentMillis;

    readSensor();
  }

  // 5. Display dropped message count
  static unsigned long previousStatusMillis = 0;

  if (currentMillis - previousStatusMillis >= 15000) {

    previousStatusMillis = currentMillis;

    Serial.print("Messages waiting: ");
    Serial.println(bufferCount);

    Serial.print("Dropped messages: ");
    Serial.println(droppedMessages);
  }
}
