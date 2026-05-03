#include <DHT.h>

#define DHTPIN 7        // Data pin connected to D2
#define DHTTYPE DHT11   // Sensor type

DHT dht(DHTPIN, DHTTYPE);

float temperature;
float humidity;

void setup() {
  Serial.begin(9600);
  dht.begin();
  delay(2000);
}

void loop() {
  humidity = dht.readHumidity();
  temperature = dht.readTemperature(); // Celsius

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT11!");
    delay(2000);
    return;
  }

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" °C   ");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  delay(200); // DHT11 updates slowly
}