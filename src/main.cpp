#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4       // Broche DATA reliée au GPIO/pin 4
#define DHTTYPE DHT11  // Type de capteur : DHT11

DHT dht(DHTPIN, DHTTYPE);

unsigned long lastReadTime = 0;
const unsigned long readInterval = 2000; // Le DHT11 nécessite au moins 2 s entre deux lectures

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  dht.begin();
  Serial.println("Initialisation du capteur DHT11...");
}

void loop() {
  unsigned long currentTime = millis();

  if (currentTime - lastReadTime >= readInterval) {
    lastReadTime = currentTime;

    float humidity = dht.readHumidity();
    float temperatureC = dht.readTemperature();          // En degrés Celsius
    float temperatureF = dht.readTemperature(true);      // En degrés Fahrenheit

    // Vérifie si l'une des lectures a échoué
    if (isnan(humidity) || isnan(temperatureC) || isnan(temperatureF)) {
      Serial.println("Erreur de lecture du DHT11 : vérifier le câblage et la résistance de tirage.");
      return;
    }

    float heatIndexC = dht.computeHeatIndex(temperatureC, humidity, false);

    Serial.print("Humidite : ");
    Serial.print(humidity, 1);
    Serial.print(" %  |  ");

    Serial.print("Temperature : ");
    Serial.print(temperatureC, 1);
    Serial.print(" °C (");
    Serial.print(temperatureF, 1);
    Serial.print(" °F)  |  ");

    Serial.print("Ressenti : ");
    Serial.print(heatIndexC, 1);
    Serial.println(" °C");
  }
}