// Fonctions communes au jumelage émetteur / récepteur – NodeMCU-32S
#pragma once
#include <Arduino.h>

#define BOUTON_BOOT 0            // bouton BOOT (GPIO0), actif à l'état bas
#define DUREE_APPUI_LONG 5000    // ms : durée d'appui pour lancer le jumelage

// Configure la broche du bouton BOOT
void initBoutonJumelage();

// Renvoie true une seule fois, au moment où le bouton BOOT atteint 5 s d'appui
bool appuiLongDetecte();

// Affiche une adresse MAC sur le moniteur série (sans retour à la ligne)
void afficherMac(const uint8_t *mac);

// Ajoute une carte comme destinataire ESP-NOW (« pair »), si ce n'est pas déjà fait
void ajouterPair(const uint8_t *mac);

// Lit en flash l'adresse MAC de la carte jumelée. Renvoie false s'il n'y en a pas.
bool chargerMacJumelee(uint8_t *mac);

// Enregistre en flash l'adresse MAC de la carte jumelée (conservée après redémarrage)
void sauvegarderMacJumelee(const uint8_t *mac);
