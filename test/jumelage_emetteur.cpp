// Test jumelage – ÉMETTEUR (module extérieur) – NodeMCU-32S
//
// - Appui long (5 s) sur BOOT (GPIO0) : la LED interne (GPIO2) clignote vite et l'émetteur
//   envoie une demande TYPE_PAIRING en broadcast (FF:FF:FF:FF:FF:FF) toutes les 500 ms,
//   pendant 15 s au maximum, jusqu'à recevoir la réponse TYPE_PAIRING_ACK du récepteur.
// - À la réception de l'ACK : la MAC du récepteur est enregistrée en flash (Preferences),
//   la LED reste fixe 2 s.
// - Une fois jumelé, il envoie un message de test au récepteur toutes les 5 s.
// - Après un redémarrage, la MAC est relue en flash : pas besoin de refaire le jumelage.
//
// Remarque : le bouton EN fait un reset de la carte, il n'est pas lisible par le programme.
#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <Preferences.h>
#include "protocole_radio.h"

#define BOUTON_BOOT 0               // bouton BOOT, actif à l'état bas
#define LED_INTERNE 2               // LED bleue de la carte
#define DUREE_APPUI_LONG 5000       // ms
#define DUREE_RECHERCHE 15000       // ms : durée maximale de la recherche du récepteur
#define PERIODE_DEMANDE 500         // ms : intervalle entre deux demandes en broadcast
#define PERIODE_CLIGNO_RAPIDE 100   // ms
#define DUREE_CONFIRMATION 2000     // ms : LED fixe après un jumelage réussi
#define PERIODE_TEST 5000           // ms : intervalle entre deux messages de test

// Message de test envoyé au récepteur une fois jumelé (strictement identique des deux côtés)
#define TYPE_TEST 3
typedef struct {
  uint8_t type;        // TYPE_TEST
  uint32_t compteur;
} MessageTest;

uint8_t adresseBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

Preferences memoire;
uint8_t macRecepteur[6];         // MAC du récepteur jumelé
bool estJumele = false;

// --- Échanges entre la fonction de rappel ESP-NOW et loop() ---
volatile bool ackRecu = false;   // une réponse TYPE_PAIRING_ACK est arrivée
uint8_t macAck[6];               // MAC du récepteur qui a répondu

// --- État du jumelage, des envois et de la LED ---
bool rechercheEnCours = false;
unsigned long debutRecherche = 0;
unsigned long dernierEnvoiDemande = 0;
bool confirmationEnCours = false;
unsigned long debutConfirmation = 0;
bool etatLed = false;
unsigned long dernierChangementLed = 0;
unsigned long dernierEnvoiTest = 0;
uint32_t compteurTest = 0;

// --- Bouton ---
bool boutonAppuye = false;
bool appuiLongTraite = false;
unsigned long debutAppui = 0;

void afficherMac(const uint8_t *mac) {
  Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

// Ajoute une carte comme destinataire ESP-NOW (« pair »), si ce n'est pas déjà fait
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

// Renvoie true une seule fois, au moment où le bouton atteint 5 s d'appui
bool appuiLongDetecte() {
  bool appuye = (digitalRead(BOUTON_BOOT) == LOW);

  if (appuye && !boutonAppuye) {
    boutonAppuye = true;
    appuiLongTraite = false;
    debutAppui = millis();
  }
  else if (!appuye && boutonAppuye) {
    boutonAppuye = false;
  }
  else if (appuye && !appuiLongTraite && millis() - debutAppui >= DUREE_APPUI_LONG) {
    appuiLongTraite = true;
    return true;
  }
  return false;
}

// Appelée par ESP-NOW à chaque message reçu : on ne fait que noter, le traitement est dans loop()
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == sizeof(MessageJumelage) && data[0] == TYPE_PAIRING_ACK) {
    memcpy(macAck, info->src_addr, 6);
    ackRecu = true;
  }
}

// Enregistre le récepteur qui a répondu
void enregistrerRecepteur() {
  // Si on était jumelé à une autre carte, on l'oublie
  if (estJumele && memcmp(macRecepteur, macAck, 6) != 0) {
    esp_now_del_peer(macRecepteur);
  }
  memcpy(macRecepteur, macAck, 6);
  ajouterPair(macRecepteur);

  memoire.putBytes("mac", macRecepteur, 6);   // sauvegarde en flash
  estJumele = true;
}

void mettreAJourLed() {
  if (confirmationEnCours) {
    digitalWrite(LED_INTERNE, HIGH);
    if (millis() - debutConfirmation >= DUREE_CONFIRMATION) {
      confirmationEnCours = false;
      digitalWrite(LED_INTERNE, LOW);
    }
  }
  else if (rechercheEnCours) {
    if (millis() - dernierChangementLed >= PERIODE_CLIGNO_RAPIDE) {
      dernierChangementLed = millis();
      etatLed = !etatLed;
      digitalWrite(LED_INTERNE, etatLed ? HIGH : LOW);
    }
  }
  else {
    digitalWrite(LED_INTERNE, LOW);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BOUTON_BOOT, INPUT_PULLUP);
  pinMode(LED_INTERNE, OUTPUT);
  digitalWrite(LED_INTERNE, LOW);

  WiFi.mode(WIFI_STA);
  delay(1500);
  Serial.print("Adresse MAC de l'emetteur : ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  // Le broadcast doit être déclaré comme pair pour pouvoir y envoyer les demandes
  ajouterPair(adresseBroadcast);

  // Relecture du jumelage enregistré en flash
  memoire.begin("jumelage", false);
  if (memoire.isKey("mac") && memoire.getBytes("mac", macRecepteur, 6) == 6) {
    estJumele = true;
    ajouterPair(macRecepteur);
    Serial.print("Recepteur deja jumele : ");
    afficherMac(macRecepteur);
    Serial.println();
  } else {
    Serial.println("Aucun recepteur jumele. Appui long (5 s) sur BOOT pour jumeler.");
  }
}

void loop() {
  // --- Appui long : début de la recherche du récepteur ---
  if (appuiLongDetecte()) {
    rechercheEnCours = true;
    debutRecherche = millis();
    dernierEnvoiDemande = millis() - PERIODE_DEMANDE;   // pour envoyer la 1re demande tout de suite
    ackRecu = false;
    Serial.println("Recherche du recepteur (15 s)...");
  }

  if (rechercheEnCours) {
    if (ackRecu) {
      // --- Le récepteur a répondu ---
      ackRecu = false;
      enregistrerRecepteur();
      rechercheEnCours = false;
      confirmationEnCours = true;
      debutConfirmation = millis();
      Serial.print("Jumelage reussi avec le recepteur ");
      afficherMac(macRecepteur);
      Serial.println();
    }
    else if (millis() - debutRecherche >= DUREE_RECHERCHE) {
      // --- Pas de réponse au bout de 15 s ---
      rechercheEnCours = false;
      Serial.println("Echec : aucun recepteur n'a repondu");
    }
    else if (millis() - dernierEnvoiDemande >= PERIODE_DEMANDE) {
      // --- Nouvelle demande en broadcast ---
      dernierEnvoiDemande = millis();
      MessageJumelage demande = {TYPE_PAIRING};
      esp_now_send(adresseBroadcast, (uint8_t *)&demande, sizeof(demande));
      Serial.println("Demande de jumelage envoyee");
    }
  } else {
    ackRecu = false;   // un ACK arrivé hors recherche est ignoré
  }

  // --- Message de test au récepteur jumelé ---
  if (estJumele && !rechercheEnCours && millis() - dernierEnvoiTest >= PERIODE_TEST) {
    dernierEnvoiTest = millis();
    MessageTest test = {TYPE_TEST, ++compteurTest};
    esp_now_send(macRecepteur, (uint8_t *)&test, sizeof(test));
    Serial.printf("Message de test n°%lu envoye\n", test.compteur);
  }

  mettreAJourLed();
  delay(20);  // anti-rebond simple
}
