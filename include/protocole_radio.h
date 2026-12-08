#pragma once
#include <Arduino.h>

// Paquet envoyé par le nœud extérieur vers le nœud intérieur via ESP-NOW
typedef struct {
  uint32_t idTrame;        // Compteur de paquets pour détecter les pertes radio
  float temperatureExt;    // Température extérieure corrigée (°C)
  float humiditeExt;       // Humidité relative extérieure corrigée (% RH)
  float humiditeAbsExt;    // Humidité absolue extérieure calculée (g/m³)
} TrameExterieure;