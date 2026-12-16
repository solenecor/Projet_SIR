// Test bouton – NodeMCU-32S
// Appui long (5 s) sur le bouton BOOT (GPIO0) : la LED interne (GPIO2) se met à clignoter
// et continue après le relâchement. Un nouvel appui long arrête le clignotement.
// Un appui court ne fait rien. Servira à entrer en mode jumelage émetteur / récepteur.
// Remarque : le bouton EN fait un reset de la carte, il n'est pas lisible par le programme.
#include <Arduino.h>

#define BOUTON_BOOT 0          // bouton BOOT, actif à l'état bas
#define LED_INTERNE 2          // LED bleue de la carte
#define DUREE_APPUI_LONG 5000  // en millisecondes
#define PERIODE_CLIGNO 250     // durée allumée (et éteinte) en millisecondes

bool clignotement = false;     // mode clignotement (futur mode jumelage) actif ?
bool etatLed = false;
unsigned long dernierChangementLed = 0;

bool boutonAppuye = false;     // le bouton est-il en train d'être appuyé ?
bool appuiLongTraite = false;  // l'appui long en cours a-t-il déjà été pris en compte ?
unsigned long debutAppui = 0;  // instant (millis) où l'appui a commencé

void setup() {
  Serial.begin(115200);
  pinMode(BOUTON_BOOT, INPUT_PULLUP);
  pinMode(LED_INTERNE, OUTPUT);
  digitalWrite(LED_INTERNE, LOW);
}

void loop() {
  // --- Lecture du bouton ---
  bool appuye = (digitalRead(BOUTON_BOOT) == LOW);

  if (appuye && !boutonAppuye) {
    // Début d'un appui
    boutonAppuye = true;
    appuiLongTraite = false;
    debutAppui = millis();
    Serial.println("Bouton appuyé...");
  }
  else if (appuye && boutonAppuye && !appuiLongTraite) {
    // Appui en cours : a-t-on atteint 5 secondes ?
    if (millis() - debutAppui >= DUREE_APPUI_LONG) {
      appuiLongTraite = true;  // une seule bascule par appui, même si on reste appuyé
      clignotement = !clignotement;
      if (clignotement) {
        Serial.println("Appui long : début du clignotement");
      } else {
        Serial.println("Appui long : fin du clignotement");
        etatLed = false;
        digitalWrite(LED_INTERNE, LOW);
      }
    }
  }
  else if (!appuye && boutonAppuye) {
    // Le bouton vient d'être relâché
    boutonAppuye = false;
    if (!appuiLongTraite) {
      Serial.println("Appui trop court, rien ne se passe");
    }
  }

  // --- Clignotement de la LED ---
  if (clignotement && millis() - dernierChangementLed >= PERIODE_CLIGNO) {
    dernierChangementLed = millis();
    etatLed = !etatLed;
    digitalWrite(LED_INTERNE, etatLed ? HIGH : LOW);
  }

  delay(20);  // anti-rebond simple
}
