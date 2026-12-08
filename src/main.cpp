#include <Arduino.h>
#include "capteur.h"
#include "protocole_radio.h"

#define DHTPIN 4
#define DHTTYPE DHT11

unsigned long lastReadTime = 0;
const unsigned long readInterval = 2000; // 2 s minimum pour le DHT11
uint32_t compteurTrames = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  initCapteur(DHTPIN, DHTTYPE);
  // À ajuster après le test d'étalonnage croisé (0.0 par défaut) :
  definirOffsetsCapteur(0.0f, 0.0f);

  Serial.println("Initialisation du capteur DHT11...");
}

void loop() {
  unsigned long currentTime = millis();

  if (currentTime - lastReadTime >= readInterval) {
    lastReadTime = currentTime;

    MesureCapteur mesure = lireCapteur();

    if (!mesure.valide) {
      Serial.print("Erreur de lecture du DHT11 (Taux d'erreur : ");
      Serial.print(obtenirTauxErreurCapteur(), 1);
      Serial.println(" %)");
      return;
    }

    // Préparation de la trame prête pour un futur envoi ESP-NOW
    TrameExterieure trame;
    trame.idTrame = ++compteurTrames;
    trame.temperatureExt = mesure.temperature;
    trame.humiditeExt = mesure.humiditeRel;
    trame.humiditeAbsExt = mesure.humiditeAbs;

    Serial.print("Trame #");
    Serial.print(trame.idTrame);
    Serial.print("  |  ");

    Serial.print("Humidite : ");
    Serial.print(trame.humiditeExt, 1);
    Serial.print(" %  |  ");

    Serial.print("Temperature : ");
    Serial.print(trame.temperatureExt, 1);
    Serial.print(" °C  |  ");

    Serial.print("Humidite absolue : ");
    Serial.print(trame.humiditeAbsExt, 2);
    Serial.print(" g/m³  |  ");

    Serial.print("Erreurs : ");
    Serial.print(obtenirTauxErreurCapteur(), 1);
    Serial.println(" %");
  }
}