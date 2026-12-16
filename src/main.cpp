// Programme principal – ÉMETTEUR (module extérieur) – NodeMCU-32S
//
// - Lit le DHT toutes les 10 s et envoie une TrameExterieure au récepteur jumelé.
// - Jumelage : appui long (5 s) sur BOOT (GPIO0) -> la LED (GPIO2) clignote vite et
//   l'émetteur envoie une demande TYPE_PAIRING en broadcast toutes les 500 ms, pendant 15 s
//   au maximum, jusqu'à la réponse TYPE_PAIRING_ACK du récepteur. La LED reste alors fixe 2 s.
// - La MAC du récepteur est enregistrée en flash : pas besoin de refaire le jumelage
//   après un redémarrage.
// - En dehors du jumelage, la LED sert au test de température (allumée si T < 19 °C).
#include <Arduino.h>
#include "capteur.h"
#include "protocole_radio.h"
#include "jumelage.h"
#include <WiFi.h>
#include <esp_now.h>
#include "espnow.h"

#define DHTPIN 4
#define DHTTYPE DHT11
#define LED_DECISION 2              // LED interne : test de température et signal de jumelage

#define DUREE_RECHERCHE 15000       // ms : durée maximale de la recherche du récepteur
#define PERIODE_DEMANDE 500         // ms : intervalle entre deux demandes en broadcast
#define PERIODE_CLIGNO_RAPIDE 100   // ms
#define DUREE_CONFIRMATION 2000     // ms : LED fixe après un jumelage réussi

unsigned long lastReadTime = 0;
const unsigned long readInterval = 10000; // une mesure et un envoi toutes les 10 secondes
uint32_t compteurTrames = 0;

uint8_t adresseBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t adresseRecepteur[6];     // MAC du récepteur jumelé (lue en flash)
bool estJumele = false;

// --- Échanges entre la fonction de rappel ESP-NOW et loop() ---
volatile bool ackRecu = false;   // une réponse TYPE_PAIRING_ACK est arrivée
uint8_t macAck[6];               // MAC du récepteur qui a répondu

// --- État du jumelage et de la LED ---
bool rechercheEnCours = false;
unsigned long debutRecherche = 0;
unsigned long dernierEnvoiDemande = 0;
bool confirmationEnCours = false;
unsigned long debutConfirmation = 0;
bool etatLed = false;
unsigned long dernierChangementLed = 0;
bool ledTemperature = false;     // test : LED allumée si T < 19 °C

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
  if (estJumele && memcmp(adresseRecepteur, macAck, 6) != 0) {
    esp_now_del_peer(adresseRecepteur);
  }
  memcpy(adresseRecepteur, macAck, 6);
  ajouterPair(adresseRecepteur);
  sauvegarderMacJumelee(adresseRecepteur);
  estJumele = true;
}

// Bouton et recherche du récepteur
void gererJumelage() {
  // --- Appui long : début de la recherche du récepteur ---
  if (appuiLongDetecte()) {
    rechercheEnCours = true;
    debutRecherche = millis();
    dernierEnvoiDemande = millis() - PERIODE_DEMANDE;   // pour envoyer la 1re demande tout de suite
    ackRecu = false;
    Serial.println("Recherche du recepteur (15 s)...");
  }

  if (!rechercheEnCours) {
    ackRecu = false;   // un ACK arrivé hors recherche est ignoré
    return;
  }

  if (ackRecu) {
    // --- Le récepteur a répondu ---
    ackRecu = false;
    enregistrerRecepteur();
    rechercheEnCours = false;
    confirmationEnCours = true;
    debutConfirmation = millis();
    Serial.print("Jumelage reussi avec le recepteur ");
    afficherMac(adresseRecepteur);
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
}

// Priorité : LED fixe après jumelage > clignotement pendant la recherche > test de température
void mettreAJourLed() {
  if (confirmationEnCours) {
    digitalWrite(LED_DECISION, HIGH);
    if (millis() - debutConfirmation >= DUREE_CONFIRMATION) {
      confirmationEnCours = false;
    }
  }
  else if (rechercheEnCours) {
    if (millis() - dernierChangementLed >= PERIODE_CLIGNO_RAPIDE) {
      dernierChangementLed = millis();
      etatLed = !etatLed;
      digitalWrite(LED_DECISION, etatLed ? HIGH : LOW);
    }
  }
  else {
    digitalWrite(LED_DECISION, ledTemperature ? HIGH : LOW);
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  pinMode(LED_DECISION, OUTPUT);
  initBoutonJumelage();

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
  esp_now_register_recv_cb(OnDataRecv);

  // Le broadcast doit être déclaré comme pair pour pouvoir y envoyer les demandes de jumelage
  ajouterPair(adresseBroadcast);

  // Relecture du jumelage enregistré en flash
  if (chargerMacJumelee(adresseRecepteur)) {
    estJumele = true;
    ajouterPair(adresseRecepteur);
    Serial.print("Recepteur deja jumele : ");
    afficherMac(adresseRecepteur);
    Serial.println();
  } else {
    Serial.println("Aucun recepteur jumele. Appui long (5 s) sur BOOT pour jumeler.");
  }
  Serial.println("Emetteur ESP-NOW pret !");
}

void loop() {
  gererJumelage();

  unsigned long currentTime = millis();

  if (currentTime - lastReadTime >= readInterval) {
    lastReadTime = currentTime;

    MesureCapteur mesure = lireCapteur();

    if (!mesure.valide) {
      Serial.print("Erreur de lecture du DHT11 (Taux d'erreur : ");
      Serial.print(obtenirTauxErreurCapteur(), 1);
      Serial.println(" %)");
    }
    else {
      // Préparation de la trame ESP-NOW
      TrameExterieure trame;
      trame.type = TYPE_MESURES;
      trame.idTrame = ++compteurTrames;
      trame.temperatureExt = mesure.temperature;
      trame.humiditeExt = mesure.humiditeRel;
      trame.humiditeAbsExt = mesure.humiditeAbs;

      // Test de la LED (appliqué par mettreAJourLed())
      if (mesure.temperature < 19.0f) {
        ledTemperature = true;
      }
      if (mesure.temperature >= 19.0f) {
        ledTemperature = false;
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

      if (estJumele) {
        send_data(adresseRecepteur, trame);
      } else {
        Serial.println("Pas de recepteur jumele : trame non envoyee");
      }
    }
  }

  mettreAJourLed();
  delay(20);  // anti-rebond simple du bouton
}
