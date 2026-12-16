// Fonctions communes au jumelage émetteur / récepteur – NodeMCU-32S
#include "jumelage.h"
#include <esp_now.h>
#include <Preferences.h>

static bool boutonAppuye = false;     // le bouton est-il en train d'être appuyé ?
static bool appuiLongTraite = false;  // l'appui long en cours a-t-il déjà été pris en compte ?
static unsigned long debutAppui = 0;  // instant (millis) où l'appui a commencé

void initBoutonJumelage() {
  pinMode(BOUTON_BOOT, INPUT_PULLUP);
}

bool appuiLongDetecte() {
  bool appuye = (digitalRead(BOUTON_BOOT) == LOW);

  if (appuye && !boutonAppuye) {
    // Début d'un appui
    boutonAppuye = true;
    appuiLongTraite = false;
    debutAppui = millis();
  }
  else if (!appuye && boutonAppuye) {
    // Le bouton vient d'être relâché
    boutonAppuye = false;
  }
  else if (appuye && !appuiLongTraite && millis() - debutAppui >= DUREE_APPUI_LONG) {
    // 5 secondes atteintes : une seule détection par appui
    appuiLongTraite = true;
    return true;
  }
  return false;
}

void afficherMac(const uint8_t *mac) {
  Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void ajouterPair(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t pair = {};
  memcpy(pair.peer_addr, mac, 6);
  pair.channel = 0;      // 0 = canal Wi-Fi actuel
  pair.encrypt = false;
  if (esp_now_add_peer(&pair) != ESP_OK) {
    Serial.println("Erreur ajout du pair");
  }
}

bool chargerMacJumelee(uint8_t *mac) {
  Preferences memoire;
  memoire.begin("jumelage", true);   // true = lecture seule
  bool trouvee = memoire.isKey("mac") && memoire.getBytes("mac", mac, 6) == 6;
  memoire.end();
  return trouvee;
}

void sauvegarderMacJumelee(const uint8_t *mac) {
  Preferences memoire;
  memoire.begin("jumelage", false);
  memoire.putBytes("mac", mac, 6);
  memoire.end();
}
