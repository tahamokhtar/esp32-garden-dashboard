// ESP32 garden sensor node: DHT11 + soil moisture probe -> InfluxDB Cloud.
//
// Before this will run, fill in the two blocks below with your own values.
// The published copy has placeholders: the original sketch carried a live
// InfluxDB token and a WiFi password, and both were removed before publishing.
// Use a write-only (or bucket-scoped) InfluxDB token here, and keep this file
// out of version control if you fill it in (see .gitignore).

#include <WiFi.h>
#include <DHT.h>
#include <InfluxDbClient.h>
#include <InfluxDbCloud.h>


// InfluxDB Configuration
#define INFLUXDB_URL    "https://us-east-1-1.aws.cloud2.influxdata.com"
#define INFLUXDB_ORG    "43ce2402976ec2ee"
#define INFLUXDB_BUCKET "project"

// WiFi credentials
#define WIFI_SSID       "YOUR_WIFI_NAME"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define INFLUXDB_TOKEN  "PASTE_YOUR_INFLUXDB_TOKEN_HERE"

// Sensor Pins
#define DHT_PIN 4
#define DHT_TYPE DHT11
#define SOIL_PIN 34

// Initialize DHT Sensor
DHT dht(DHT_PIN, DHT_TYPE);

// Initialize InfluxDB Client
InfluxDBClient influx(
  INFLUXDB_URL,
  INFLUXDB_ORG,
  INFLUXDB_BUCKET,
  INFLUXDB_TOKEN,
  InfluxDbCloud2CACert
);

// Create Data Point
Point sensorPoint("environment");

// Send Data to InfluxDB
void sendToInflux(float temperature, float humidity, int soilRaw) {

  sensorPoint.clearFields();

 if (!isnan(temperature))
    sensorPoint.addField("temperature", temperature);

if (!isnan(humidity))
    sensorPoint.addField("humidity", humidity);

sensorPoint.addField("soil_raw", soilRaw);

  if (influx.writePoint(sensorPoint)) {
    Serial.println("Written to InfluxDB");
  } else {
    Serial.print("InfluxDB write failed: ");
    Serial.println(influx.getLastErrorMessage());
  }
}

void setup() {

  Serial.begin(115200);

  // Initialize Sensors
  dht.begin();
  pinMode(SOIL_PIN, INPUT);

  // Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nWiFi Connected!");

  // Synchronize Time
  timeSync("UTC1", "pool.ntp.org", "time.nis.gov");

  // Add Device Tag
  sensorPoint.addTag("device", "esp32-garden");

  // Check InfluxDB Connection
  if (influx.validateConnection()) {
    Serial.print("Connected to InfluxDB: ");
    Serial.println(influx.getServerUrl());
  } else {
    Serial.print("InfluxDB connection failed: ");
    Serial.println(influx.getLastErrorMessage());
  }
}

void loop() {

  // Read DHT11 Sensor
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // Read Soil Moisture Sensor
  int soilRaw = analogRead(SOIL_PIN);

  // Print Sensor Readings
  Serial.println("—— Sensor Readings ——");

  Serial.print("Temperature: ");
  Serial.println(temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity);

  Serial.print("Soil Raw: ");
  Serial.println(soilRaw);

  // Send Data to InfluxDB
  sendToInflux(temperature, humidity, soilRaw);

  delay(5000);
}