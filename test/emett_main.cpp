#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

// Adresse MAC du RÉCEPTEUR : 80:F3:DA:60:A4:28
uint8_t adresseRecepteur[] = {0x80, 0xF3, 0xDA, 0x60, 0xA4, 0x28};

// Structure des données envoyées (strictement identique sur le récepteur)
typedef struct struct_message {
  int id;
  float temperature;
  float humidite;
} struct_message;

struct_message donneesEnvoyees;
int compteur = 0;

// Appelée après chaque envoi : indique si le récepteur a bien accusé réception
void OnDataSent(const esp_now_send_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "  -> livre" : "  -> ECHEC de livraison");
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }
  esp_now_register_send_cb(OnDataSent);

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
  // Valeurs de test (seront remplacées par les mesures du DHT22)
  donneesEnvoyees.id = compteur++;
  donneesEnvoyees.temperature = 20.0 + random(0, 100) / 10.0;
  donneesEnvoyees.humidite = 40.0 + random(0, 300) / 10.0;

  Serial.printf("Envoi ID %d | Temp: %.1f C | Hum: %.1f %%\n",
                donneesEnvoyees.id, donneesEnvoyees.temperature, donneesEnvoyees.humidite);
  esp_now_send(adresseRecepteur, (uint8_t *)&donneesEnvoyees, sizeof(donneesEnvoyees));

  delay(10000);   // un envoi toutes les 10 secondes
}
