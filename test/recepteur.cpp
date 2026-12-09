#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

#define LED_INTERNE 2

typedef struct struct_message {
  uint32_t idTrame;        // Compteur de paquets pour détecter les pertes radio
  float temperatureExt;    // Température extérieure corrigée (°C)
  float humiditeExt;       // Humidité relative extérieure corrigée (% RH)
  float humiditeAbsExt; 
} struct_message;

struct_message donneesRecues;
volatile bool nouveauMessage = false;

void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  if (len != sizeof(donneesRecues)) return;   // paquet invalide
  memcpy(&donneesRecues, incomingData, sizeof(donneesRecues));
  nouveauMessage = true;                      // traitement fait dans loop()
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_INTERNE, OUTPUT);

  WiFi.mode(WIFI_STA);
  delay(1500);
  Serial.print("Adresse MAC du récepteur : ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("Recepteur ESP-NOW pret !");
}

void loop() {
  if (nouveauMessage) {
    nouveauMessage = false;
    digitalWrite(LED_INTERNE, HIGH);
    Serial.printf("Recu -> ID: %lu | Temp: %.1f C | Hum: %.1f %% | Hum absolue: %.1f %%\n",
                  donneesRecues.idTrame, donneesRecues.temperatureExt, donneesRecues.humiditeExt, donneesRecues.humiditeAbsExt);
    delay(100);
    digitalWrite(LED_INTERNE, LOW);
  }
}
