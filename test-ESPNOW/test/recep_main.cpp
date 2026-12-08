#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

#define LED_INTERNE 2

typedef struct struct_message {
  int id;
  float temperature;
  float humidite;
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
    Serial.printf("Recu -> ID: %d | Temp: %.1f C | Hum: %.1f %%\n",
                  donneesRecues.id, donneesRecues.temperature, donneesRecues.humidite);
    delay(100);
    digitalWrite(LED_INTERNE, LOW);
  }
}
