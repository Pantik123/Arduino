#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>

const char* ssid ="OG Buda";
const char* password = "Fucking_pASS";
const char* serverAddress = "192.168.8.105"; // IP address of your local server
const int serverPort = 80; // Port number for HTTP

void setup() {
  Serial.begin(9600);
  delay(10);

  // Connect to WiFi
  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  sendSensorDataToServer();
}

void loop() {

}


void sendSensorDataToServer() {
  // Read sensor data (example values)
  float temperature = 25.5;
  float humidity = 60.0;
  float pressure = 1013.25;
  float weight = 50.5;

  // Create JSON object
  StaticJsonDocument<200> jsonDocument;
  jsonDocument["temperature"] = temperature;
  jsonDocument["humidity"] = humidity;
  jsonDocument["pressure"] = pressure;
  jsonDocument["weight"] = weight;

  // Serialize JSON to a string
  String jsonString;
  serializeJson(jsonDocument, jsonString);

  // Establish connection with the server
  WiFiClient client;
  if (!client.connect(serverAddress, serverPort)) {
    Serial.println("Connection failed");
    return;
  }

  // Construct HTTP POST request
  String postRequest = "POST /upload.php HTTP/1.1\r\n";
  postRequest += "Host: ";
  postRequest += serverAddress;
  postRequest += "\r\n";
  postRequest += "Content-Type: application/json\r\n";
  postRequest += "Content-Length: ";
  postRequest += jsonString.length();
  postRequest += "\r\n\r\n";
  postRequest += jsonString;

  // Send the request
  client.print(postRequest);
  Serial.println("Request sent");

  // Wait for response from server
  while (client.connected() && !client.available()) {
    delay(1);
  }

  // Read response from server
  while (client.available()) {
    String responseLine = client.readStringUntil('\r');
    Serial.print(responseLine);
  }

  Serial.println();
  Serial.println("Response received");

  client.stop(); // Close the connection
}
