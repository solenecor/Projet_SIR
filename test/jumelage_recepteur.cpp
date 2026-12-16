// Test jumelage – RÉCEPTEUR (module intérieur) – NodeMCU-32S
//
// - Appui long (5 s) sur BOOT (GPIO0) : ouvre une fenêtre de jumelage de 15 s,
//   la LED interne (GPIO2) clignote vite.
// - Pendant la fenêtre, une demande TYPE_PAIRING reçue en broadcast est acceptée :
//   on enregistre la MAC de l'émetteur en flash (Preferences) et on répond TYPE_PAIRING_ACK.
//   La LED reste alors fixe 2 s.
// - Après un redémarrage, la MAC est relue en flash : pas besoin de refaire le jumelage.
// - Seuls les messages venant de l'émetteur jumelé sont pris en compte.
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
#define DUREE_FENETRE 15000         // ms : durée de la fenêtre de jumelage
#define PERIODE_CLIGNO_RAPIDE 100   // ms
#define DUREE_CONFIRMATION 2000     // ms : LED fixe après un jumelage réussi

// Message de test envoyé par l'émetteur une fois jumelé (strictement identique des deux côtés)
#define TYPE_TEST 3
typedef struct {
  uint8_t type;        // TYPE_TEST
  uint32_t compteur;
} MessageTest;

Preferences memoire;
uint8_t macEmetteur[6];          // MAC de l'émetteur jumelé
bool estJumele = false;

// --- Échanges entre la fonction de rappel ESP-NOW et loop() ---
volatile bool demandeRecue = false;   // une demande TYPE_PAIRING est arrivée
uint8_t macDemande[6];                // MAC de l'émetteur qui a fait la demande
volatile bool testRecu = false;       // un message de test de l'émetteur jumelé est arrivé
MessageTest messageTest;
volatile bool messageIgnore = false;  // un message d'une carte inconnue a été ignoré

// --- État du jumelage et de la LED ---
bool fenetreOuverte = false;
unsigned long debutFenetre = 0;
bool confirmationEnCours = false;
unsigned long debutConfirmation = 0;
bool etatLed = false;
unsigned long dernierChangementLed = 0;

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
  if (len == sizeof(MessageJumelage) && data[0] == TYPE_PAIRING) {
    memcpy(macDemande, info->src_addr, 6);
    demandeRecue = true;
  }
  else if (len == sizeof(MessageTest) && data[0] == TYPE_TEST) {
    if (estJumele && memcmp(info->src_addr, macEmetteur, 6) == 0) {
      memcpy(&messageTest, data, sizeof(MessageTest));
      testRecu = true;
    } else {
      messageIgnore = true;
    }
  }
}

// Enregistre l'émetteur qui a fait la demande et lui répond
void accepterJumelage() {
  // Si on était jumelé à une autre carte, on l'oublie
  if (estJumele && memcmp(macEmetteur, macDemande, 6) != 0) {
    esp_now_del_peer(macEmetteur);
  }
  memcpy(macEmetteur, macDemande, 6);
  ajouterPair(macEmetteur);   // obligatoire avant de lui envoyer un message direct

  MessageJumelage ack = {TYPE_PAIRING_ACK};
  esp_now_send(macEmetteur, (uint8_t *)&ack, sizeof(ack));

  memoire.putBytes("mac", macEmetteur, 6);   // sauvegarde en flash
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
  else if (fenetreOuverte) {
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
  Serial.print("Adresse MAC du recepteur : ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  // Relecture du jumelage enregistré en flash
  memoire.begin("jumelage", false);
  if (memoire.isKey("mac") && memoire.getBytes("mac", macEmetteur, 6) == 6) {
    estJumele = true;
    ajouterPair(macEmetteur);
    Serial.print("Emetteur deja jumele : ");
    afficherMac(macEmetteur);
    Serial.println();
  } else {
    Serial.println("Aucun emetteur jumele. Appui long (5 s) sur BOOT pour jumeler.");
  }
}

void loop() {
  // --- Appui long : ouverture de la fenêtre de jumelage ---
  if (appuiLongDetecte()) {
    fenetreOuverte = true;
    debutFenetre = millis();
    Serial.println("Fenetre de jumelage ouverte (15 s)...");
  }

  // --- Fin de la fenêtre sans demande reçue ---
  if (fenetreOuverte && millis() - debutFenetre >= DUREE_FENETRE) {
    fenetreOuverte = false;
    Serial.println("Echec : aucune demande de jumelage recue");
  }

  // --- Demande de jumelage reçue ---
  if (demandeRecue) {
    demandeRecue = false;
    bool memeEmetteur = estJumele && memcmp(macDemande, macEmetteur, 6) == 0;

    if (fenetreOuverte || memeEmetteur) {
      // Si c'est l'émetteur déjà jumelé (par exemple notre ACK s'est perdu),
      // on lui répond même hors fenêtre : on le connaît déjà.
      accepterJumelage();
      fenetreOuverte = false;
      confirmationEnCours = true;
      debutConfirmation = millis();
      Serial.print("Jumelage reussi avec l'emetteur ");
      afficherMac(macEmetteur);
      Serial.println();
    } else {
      Serial.print("Demande de jumelage ignoree (fenetre fermee) de ");
      afficherMac(macDemande);
      Serial.println();
    }
  }

  // --- Messages de test ---
  if (testRecu) {
    testRecu = false;
    Serial.printf("Message de test n°%lu recu de l'emetteur jumele\n", messageTest.compteur);
  }
  if (messageIgnore) {
    messageIgnore = false;
    Serial.println("Message ignore : il ne vient pas de l'emetteur jumele");
  }

  mettreAJourLed();
  delay(20);  // anti-rebond simple
}
