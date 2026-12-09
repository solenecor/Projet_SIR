#include <Arduino.h>
#include "capteur.h"
#include "protocole_radio.h"
#include <WiFi.h>
#include <esp_now.h>
#include "espnow.h"

#define DHTPIN 4
#define DHTTYPE DHT11
#define LED_INTERNE 2
#define LED_DECISION 1

unsigned long lastReadTime = 0;
const unsigned long readInterval = 2000; // 10 
uint32_t compteurTrames = 0;

// Adresse MAC du RÉCEPTEUR : 80:F3:DA:60:A4:28
uint8_t adresseRecepteur[] = {0x80, 0xF3, 0xDA, 0x60, 0xA4, 0x28};

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  pinMode(LED_INTERNE, OUTPUT);
  pinMode(LED_DECISION, OUTPUT);

  while (!Serial) {
    delay(10);
  }

  initCapteur(DHTPIN, DHTTYPE);
  // À ajuster après le test d'étalonnage croisé (0.0 par défaut) :
  definirOffsetsCapteur(0.0f, 0.0f);

  Serial.println("Initialisation du capteur DHT11...");


  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }

  // Déclare le récepteur comme destinataire (« peer »)
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, adresseRecepteur, 6);
  peer.channel = 0;      // 0 = canal Wi-Fi actuel
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Erreur ajout du recepteur");
    return;
  }
  Serial.println("Emetteur ESP-NOW pret !");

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

    if (mesure.temperature < 19.0f) {
      digitalWrite(LED_DECISION, HIGH);
    }
    if (mesure.temperature >= 19.0f) {
      digitalWrite(LED_DECISION, LOW);
    }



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

    send_data(adresseRecepteur, trame);
  }
}