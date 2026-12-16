#pragma once
#include <Arduino.h>

// Types de messages ESP-NOW : le premier octet de chaque message donne son type.
// Le récepteur vérifie aussi la longueur exacte du message.
#define TYPE_PAIRING      1   // émetteur -> tous (broadcast FF:FF:FF:FF:FF:FF) : « je cherche un récepteur »
#define TYPE_PAIRING_ACK  2   // récepteur -> émetteur : « c'est moi, je t'ai enregistré »
#define TYPE_MESURES      3   // émetteur -> récepteur jumelé : mesures extérieures

// Paquet envoyé par le nœud extérieur vers le nœud intérieur via ESP-NOW
typedef struct {
  uint8_t type;            // TYPE_MESURES
  uint32_t idTrame;        // Compteur de paquets pour détecter les pertes radio
  float temperatureExt;    // Température extérieure corrigée (°C)
  float humiditeExt;       // Humidité relative extérieure corrigée (% RH)
  float humiditeAbsExt;    // Humidité absolue extérieure calculée (g/m³)
} TrameExterieure;

// Message de jumelage entre le nœud extérieur (émetteur) et le nœud intérieur (récepteur).
// L'adresse MAC de l'expéditeur n'est pas dans le message : on la lit dans info->src_addr.
typedef struct {
  uint8_t type;            // TYPE_PAIRING ou TYPE_PAIRING_ACK
} MessageJumelage;
