#include "config.h"
#include "mqtt.h"
#include "network.h"
#include <PubSubClient.h>

#define MQTT_BROKER  "10.0.1.58"
#define MQTT_PORT    1883
#define MQTT_TOPIC   "uca/iot/master"
#define MQTT_PERIOD  10000  

static WiFiClient   espClient;
static PubSubClient mqttClient(espClient);

static void reconnect() {
  if (mqttClient.connected()) return;

  static unsigned long lastAttempt = 0;
  if (millis() - lastAttempt < 5000) return;
  lastAttempt = millis();

  String clientId = "ESP32-" + WiFi.macAddress();
  Serial.print("Connexion MQTT... ");
  if (mqttClient.connect(clientId.c_str())) {
    Serial.println("connecté !");
  } else {
    Serial.printf("échec, rc=%d\n", mqttClient.state());
  }
}

void setupMQTT() {
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(512);
  Serial.printf("MQTT broker : %s:%d  topic : %s\n", MQTT_BROKER, MQTT_PORT, MQTT_TOPIC);
}

void mqttLoop() {
  if (WiFi.status() != WL_CONNECTED) return;

  reconnect();
  if (!mqttClient.connected()) return;

  mqttClient.loop();

  static unsigned long lastPublish = 0;
  if (millis() - lastPublish >= MQTT_PERIOD) {
    lastPublish = millis();
    String payload = buildJson();
    bool ok = mqttClient.publish(MQTT_TOPIC, payload.c_str());
    Serial.printf("MQTT publish → %s\n", ok ? "OK" : "FAIL");
  }
}
