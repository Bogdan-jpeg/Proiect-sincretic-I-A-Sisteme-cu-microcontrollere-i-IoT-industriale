#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

WiFiClientSecure espClient;   // Secure client for TLS
PubSubClient client(espClient);

// -------------------------
// WiFi Configuration
// -------------------------
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// -------------------------
// HiveMQ Cloud Configuration
// -------------------------
const char* mqtt_server = "dc46b36c950f4ab8aed8de8aae8b682c.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;

const char* mqtt_user = "Hivemq.test123";
const char* mqtt_pass = "Hivemq.test123";

// -------------------------
// PIR Sensor Configuration
// -------------------------
const int sensorPins[] = {4, 16, 17, 5, 18};
const int sensorCount = sizeof(sensorPins) / sizeof(sensorPins[0]);

int ledPins[] = {-1, -1, -1, -1, -1};

int lastState[sensorCount];
unsigned long lastDebounceTime[sensorCount];
const unsigned long debounceDelay = 50; // ms

// Room names for MQTT topics
const char* roomNames[] = {
  "bedroom",
  "hallway",
  "bathroom",
  "livingroom",
  "kitchen"
};

// -------------------------
// WiFi + MQTT Setup
// -------------------------
void setup_wifi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT... ");

    // Connect with username + password (HiveMQ Cloud requires this)
    if (client.connect("ESP32_PIR_Client", mqtt_user, mqtt_pass)) {
      Serial.println("connected!");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 2 seconds...");
      delay(2000);
    }
  }
}

// -------------------------
// Setup
// -------------------------
void setup() {
  Serial.begin(115200);
  delay(100);

  setup_wifi();

  // Required for Wokwi to accept TLS without certificates
  espClient.setInsecure();

  // Set HiveMQ Cloud server + port
  client.setServer(mqtt_server, mqtt_port);

  for (int i = 0; i < sensorCount; i++) {
    pinMode(sensorPins[i], INPUT);
    lastState[i] = digitalRead(sensorPins[i]);
    lastDebounceTime[i] = 0;

    if (ledPins[i] >= 0) {
      pinMode(ledPins[i], OUTPUT);
      digitalWrite(ledPins[i], lastState[i]);
    }
  }

  Serial.println("ESP32 PIR + MQTT monitor started");
}

// -------------------------
// Main Loop
// -------------------------
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  for (int i = 0; i < sensorCount; i++) {
    int reading = digitalRead(sensorPins[i]);

    if (reading != lastState[i]) {
      if (lastDebounceTime[i] == 0) {
        lastDebounceTime[i] = millis();
      } else if (millis() - lastDebounceTime[i] >= debounceDelay) {

        int previous = lastState[i];
        lastState[i] = reading;
        lastDebounceTime[i] = 0;

        if (ledPins[i] >= 0) {
          digitalWrite(ledPins[i], lastState[i]);
        }

        // MQTT topic for this room
        String topic = "home/" + String(roomNames[i]) + "/motion";

        // Rising edge
        if (lastState[i] == HIGH && previous == LOW) {
          String msg = "activated";
          Serial.printf("Sensor activated in the %s!\n", roomNames[i]);
          client.publish(topic.c_str(), msg.c_str());
        }

        // Falling edge
        if (lastState[i] == LOW && previous == HIGH) {
          String msg = "deactivated";
          Serial.printf("Sensor deactivated in the %s!\n", roomNames[i]);
          client.publish(topic.c_str(), msg.c_str());
        }
      }
    } else {
      lastDebounceTime[i] = 0;
    }
  }

  delay(10);
}
