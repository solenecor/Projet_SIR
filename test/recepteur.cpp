// Programme principal – RÉCEPTEUR (module intérieur) – NodeMCU-32S
//
// - Reçoit les TrameExterieure de l'émetteur jumelé et les affiche. La LED (GPIO2) flashe
//   brièvement à chaque trame reçue. Les trames d'une autre carte sont ignorées.
// - Jumelage : appui long (5 s) sur BOOT (GPIO0) -> fenêtre de 15 s, la LED clignote vite.
//   Une demande TYPE_PAIRING reçue pendant la fenêtre est acceptée : la MAC de l'émetteur
//   est enregistrée en flash et on répond TYPE_PAIRING_ACK. La LED reste alors fixe 2 s.
// - Après un redémarrage, la MAC est relue en flash : pas besoin de refaire le jumelage.
#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include "protocole_radio.h"
#include "jumelage.h"

#define LED_INTERNE 2
#define DUREE_FENETRE 15000         // ms : durée de la fenêtre de jumelage
#define PERIODE_CLIGNO_RAPIDE 100   // ms
#define DUREE_CONFIRMATION 2000     // ms : LED fixe après un jumelage réussi
#define DUREE_FLASH 100             // ms : flash de la LED à chaque trame reçue

uint8_t macEmetteur[6];          // MAC de l'émetteur jumelé (lue en flash)
bool estJumele = false;

// --- Échanges entre la fonction de rappel ESP-NOW et loop() ---
TrameExterieure donneesRecues;
volatile bool nouveauMessage = false;  // une trame de l'émetteur jumelé est arrivée
volatile bool messageIgnore = false;   // une trame d'une carte inconnue a été ignorée
volatile bool demandeRecue = false;    // une demande TYPE_PAIRING est arrivée
uint8_t macDemande[6];                 // MAC de l'émetteur qui a fait la demande

// --- État du jumelage et de la LED ---
bool fenetreOuverte = false;
unsigned long debutFenetre = 0;
bool confirmationEnCours = false;
unsigned long debutConfirmation = 0;
bool etatLed = false;
unsigned long dernierChangementLed = 0;
bool flashEnCours = false;
unsigned long debutFlash = 0;

// Appelée par ESP-NOW à chaque message reçu : on ne fait que noter, le traitement est dans loop()
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  if (len == sizeof(MessageJumelage) && incomingData[0] == TYPE_PAIRING) {
    memcpy(macDemande, info->src_addr, 6);
    demandeRecue = true;
  }
  else if (len == sizeof(TrameExterieure) && incomingData[0] == TYPE_MESURES) {
    if (estJumele && memcmp(info->src_addr, macEmetteur, 6) == 0) {
      memcpy(&donneesRecues, incomingData, sizeof(donneesRecues));
      nouveauMessage = true;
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

  sauvegarderMacJumelee(macEmetteur);
  estJumele = true;
}

// Bouton, fenêtre de jumelage et demandes reçues
void gererJumelage() {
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
}

// Priorité : LED fixe après jumelage > clignotement de la fenêtre > flash de réception
void mettreAJourLed() {
  if (confirmationEnCours) {
    digitalWrite(LED_INTERNE, HIGH);
    if (millis() - debutConfirmation >= DUREE_CONFIRMATION) {
      confirmationEnCours = false;
    }
  }
  else if (fenetreOuverte) {
    if (millis() - dernierChangementLed >= PERIODE_CLIGNO_RAPIDE) {
      dernierChangementLed = millis();
      etatLed = !etatLed;
      digitalWrite(LED_INTERNE, etatLed ? HIGH : LOW);
    }
  }
  else if (flashEnCours) {
    digitalWrite(LED_INTERNE, HIGH);
    if (millis() - debutFlash >= DUREE_FLASH) {
      flashEnCours = false;
    }
  }
  else {
    digitalWrite(LED_INTERNE, LOW);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_INTERNE, OUTPUT);
  initBoutonJumelage();

  WiFi.mode(WIFI_STA);
  delay(1500);
  Serial.print("Adresse MAC du récepteur : ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  // Relecture du jumelage enregistré en flash
  if (chargerMacJumelee(macEmetteur)) {
    estJumele = true;
    ajouterPair(macEmetteur);
    Serial.print("Emetteur deja jumele : ");
    afficherMac(macEmetteur);
    Serial.println();
  } else {
    Serial.println("Aucun emetteur jumele. Appui long (5 s) sur BOOT pour jumeler.");
  }
  Serial.println("Recepteur ESP-NOW pret !");
}

void loop() {
  gererJumelage();

  if (nouveauMessage) {
    nouveauMessage = false;
    flashEnCours = true;
    debutFlash = millis();
    Serial.printf("Recu -> ID: %lu | Temp: %.1f C | Hum: %.1f %% | Hum absolue: %.1f %%\n",
                  donneesRecues.idTrame, donneesRecues.temperatureExt, donneesRecues.humiditeExt, donneesRecues.humiditeAbsExt);
  }

  if (messageIgnore) {
    messageIgnore = false;
    Serial.println("Trame ignoree : elle ne vient pas de l'emetteur jumele");
  }

  mettreAJourLed();
  delay(20);  // anti-rebond simple du bouton
}
