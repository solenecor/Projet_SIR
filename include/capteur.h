//Déclarations des fonctions du module capteur
#pragma once
#include <Arduino.h>
#include <DHT.h>

struct MesureCapteur {
  float temperature;   // Température corrigée (°C)
  float humiditeRel;   // Humidité relative corrigée (% RH)
  float humiditeAbs;   // Humidité absolue (g/m³)
  bool valide;         // true si la lecture DHT a réussi, false en cas d'erreur
};

// Initialise le capteur DHT sur la broche choisie (par défaut GPIO 4, DHT11)
void initCapteur(uint8_t pin = 4, uint8_t type = DHT11);

// Applique les corrections d'offset issues du protocole d'étalonnage (Niveau 1)
void definirOffsetsCapteur(float offsetTemp, float offsetHum);

// Lit le capteur, applique les offsets et calcule l'humidité absolue
MesureCapteur lireCapteur();

// Calcule l'humidité absolue en g/m³ à partir de T (°C) et RH (%)
float calculerHumiditeAbsolue(float temperatureC, float humiditeRel);

// Renvoie le pourcentage d'erreurs de lecture 1-Wire depuis le démarrage
float obtenirTauxErreurCapteur();