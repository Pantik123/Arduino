#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <LoRa.h>
#include <ArduinoJson.h>

// Константи
const char* ssid = "OG Buda";
const char* password = "Fucking_pASS";
const char* serverAddress = "192.168.8.105";
const int serverPort = 80;
const int device_id = 45654701;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 2 * 60 * 1000;

void setup() {
  Serial.begin(9600);
  delay(10);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi connected");
  Serial.println(WiFi.localIP());

  LoRa.setPins(15, 16, 2);
  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  } else {
    Serial.println("Starting LoRa success!");
  }
}

void loop() {
  // Зчитування даних  
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String receivedPacket = "";
    while (LoRa.available()) {
      receivedPacket += (char)LoRa.read();
    }
    Serial.print("Received packet: ");
    Serial.print(receivedPacket);
    Serial.print("' with RSSI ");
    Serial.println(LoRa.packetRssi());

    StaticJsonDocument<512> jsonDocument;
    DeserializationError error = deserializeJson(jsonDocument, receivedPacket);
    if (error) {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.c_str());
      return;
    }

    // Перевірка цілісності 
    if (jsonDocument.containsKey("temperature_bme") &&
        jsonDocument.containsKey("humidity_bme") &&
        jsonDocument.containsKey("pressure_bme") &&
        jsonDocument.containsKey("weight") &&
        jsonDocument.containsKey("temperature_dht") &&
        jsonDocument.containsKey("humidity_dht") &&
        jsonDocument.containsKey("timestamp") &&
        jsonDocument.containsKey("harmful_gas") &&
        jsonDocument.containsKey("resistance") &&
        jsonDocument.containsKey("ppm") &&
        jsonDocument.containsKey("battery_level")) {

      Serial.println("Всі дані в наявності");
      sendSensorDataToServer(jsonDocument);
    } else {
      Serial.println("Дані втрачено!");
    }
  }
}

void sendSensorDataToServer(const JsonDocument& jsonDocument) {
  String jsonString;
  serializeJson(jsonDocument, jsonString);

  WiFiClient client;
  if (!client.connect(serverAddress, serverPort)) {
    Serial.println("Connection failed");
    return;
  }

  String postRequest = "POST /upload.php HTTP/1.1\r\n";
  postRequest += "Host: ";
  postRequest += serverAddress;
  postRequest += "\r\n";
  postRequest += "Content-Type: application/json\r\n";
  postRequest += "Content-Length: ";
  postRequest += jsonString.length();
  postRequest += "\r\n\r\n";
  postRequest += jsonString;

  client.print(postRequest);
  Serial.println("Request sent");

  unsigned long timeout = millis() + 10000;
  while (!client.available() && millis() < timeout) {
    delay(1);
  }

  if (client.available()) {
    while (client.available()) {
      String responseLine = client.readStringUntil('\r');
      Serial.print(responseLine);
    }
    Serial.println("Response received");
    client.stop();
  } else {
    Serial.println("Error: Timeout occurred, data not received");
    client.stop();
    delay(60000);
  }
}
