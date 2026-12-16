#include <esp_now.h>
#include "protocole_radio.h"
#include <WiFi.h>
#include <Arduino.h>

void send_data(uint8_t *adresseRecepteur, TrameExterieure trame) {  

  Serial.printf("Envoi ID: %lu | Temp: %.1f C | Hum: %.1f %% | Hum absolue: %.1f %%\n",
            trame.idTrame, trame.temperatureExt, trame.humiditeExt, trame.humiditeAbsExt);
  esp_now_send(adresseRecepteur, (uint8_t *)&trame, sizeof(trame));
  // Pas de delay() ici : le rythme d'envoi est géré dans loop() avec millis(),
  // pour que le bouton de jumelage reste lu en permanence.
}