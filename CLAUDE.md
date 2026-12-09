# Projet SIR – LED « ouvrir la fenêtre ? »

Projet de cours SIR (4TC, INSA Lyon), équipe de 4.
Objectif : un système simple qui indique, par la couleur d'une LED, s'il est pertinent d'ouvrir la fenêtre
pendant un épisode de chaleur. Il doit être installé et testé en conditions réelles pendant plusieurs jours.

## Architecture retenue
- **Deux modules** :
  - **Extérieur** : mesure T_ext et HR_ext, et envoie les mesures périodiquement au module intérieur.
    Le boîtier est un abri blanc ventilé qui le protège de la pluie et du soleil direct.
  - **Intérieur** : mesure T_int et HR_int, reçoit les mesures extérieures, exécute l'algorithme de décision
    et pilote la LED (+ un signal sonore). Il est placé dans une pièce de vie.
- **Microcontrôleurs** : ESP32. Cartes disponibles : 6 × NodeMCU-32S, 2 × ESP32-C6-DevKitC-1 (Espressif).
- **Liaison radio** : ESP-NOW, une liaison directe entre les deux ESP32, sans réseau Wi-Fi à configurer.
- **Capteur température/humidité** : DHT22 proposé (plutôt que le DHT11, trop imprécis).
- **Alimentation** : USB au départ. Batterie seulement si le temps le permet.
- **Interface** : LED (vert / rouge), bip pour prévenir et aider à l'appairage, boutons pour l'appairage.
- **Boîtiers** : imprimés en 3D à l'I-Factory (INSA Lyon).

## Logique de décision (pistes)
- Comparer T_int et T_ext, et aussi l'**humidité absolue** (ou le point de rosée) : un air extérieur plus frais
  mais saturé (par exemple après une pluie d'été) ne doit pas faire conseiller d'ouvrir.
- Prévoir une **hystérésis** (écart minimal) et un **lissage temporel**, pour que la LED ne change pas d'avis
  à chaque micro-variation.

## Phases du projet (milestones GitHub)
1. Exploration / découverte et définition (4 déc. 2026)
2. Développement (15 janv. 2027)
3. Livrable : démo et rapport (27 janv. 2027)
4. Vérification et validation (29 janv. 2027)

## Organisation
- Gestion de projet : GitHub Projects (tableau « SIR »), issues dans ce dépôt, labels `code`, `matériel`,
  `mesures`, `bloquant`.
- Notes d'équipe et comptes rendus : Google Doc « SIR ». Le lien n'est pas mis ici, car le dépôt est public.

## Consignes pour Claude
- Répondre en français.
- Code embarqué : ESP32 (préciser à chaque fois s'il s'agit du NodeMCU-32S ou de l'ESP32-C6, car les broches
  et les radios diffèrent).
- Garder le code simple et lisible : c'est un projet étudiant, pas un produit industriel.
