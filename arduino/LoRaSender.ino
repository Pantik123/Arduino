#include <ArduinoJson.h>
#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <HX711.h>
#include <DHT.h>
#include <MQ135.h>

#define DHTPIN 8
#define DHTTYPE DHT22
#define DOUT_PIN 5
#define SCK_PIN 4
#define PIN_MQ135 A0

Adafruit_BME280 bme;
HX711 scale;
DHT dht(DHTPIN, DHTTYPE);
MQ135 mq135_sensor(PIN_MQ135);

int SyncWord = 0x22;
int counter = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println("LoRa Sender");

  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }
  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(62.5E3);
  LoRa.setCodingRate4(8);
  LoRa.setSyncWord(SyncWord);

  if (!bme.begin(0x76)) Serial.println("Error connecting !");
  scale.begin(DOUT_PIN, SCK_PIN);
  dht.begin();
}

void loop() {
  Serial.print("Sending packet: ");
  Serial.println(counter);

  DynamicJsonDocument jsonDocument(512);
  jsonDocument["temperature"] = bme.readTemperature();
  jsonDocument["humidity"] = bme.readHumidity();
  jsonDocument["pressure"] = bme.readPressure();
  jsonDocument["weight"] = scale.get_tare();
  jsonDocument["temperature_dht"] = dht.readTemperature();
  jsonDocument["humidity_dht"] = dht.readHumidity();
  jsonDocument["rzero"] = mq135_sensor.getRZero();
  jsonDocument["corrected_rzero"] = mq135_sensor.getCorrectedRZero(jsonDocument["temperature"], jsonDocument["humidity"]);
  jsonDocument["resistance"] = mq135_sensor.getResistance();
  jsonDocument["ppm"] = mq135_sensor.getPPM();
  jsonDocument["corrected_ppm"] = mq135_sensor.getCorrectedPPM(jsonDocument["temperature"], jsonDocument["humidity"]);

  String jsonString;
  serializeJson(jsonDocument, jsonString);
  
  LoRa.beginPacket();
  LoRa.print(jsonString);
  LoRa.endPacket();
  counter++;

  delay(5000);
}
