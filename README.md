# Projet_SIR
# Projet SIR – Quand ouvrir la fenêtre ?

Projet de cours SIR (4TC, INSA Lyon).

Pendant un épisode de chaleur, ouvrir la fenêtre au bon moment rafraîchit un logement. L'ouvrir au mauvais moment le réchauffe ou l'humidifie. Notre système indique à l'habitant, par la couleur d'une LED, s'il est pertinent d'ouvrir maintenant.

## Principe

Le système compare l'air intérieur et l'air extérieur :
- **température** : est-ce qu'il fait plus frais dehors ?
- **humidité absolue** : est-ce que l'air extérieur est plus sec ? Un air frais mais saturé, par exemple après une pluie d'été, ne doit pas faire conseiller d'ouvrir.

Une **hystérésis** (un écart minimal) et un **lissage dans le temps** évitent que la LED change d'avis à chaque petite variation.

## Architecture

```
[Module extérieur]  --- ESP-NOW --->  [Module intérieur]
 ESP32 + capteur T/HR                  ESP32 + capteur T/HR
 abri blanc ventilé                    algorithme de décision
                                       LED + buzzer + bouton
```

- **Module extérieur** : mesure la température et l'humidité, et les envoie périodiquement. Il est placé dans un abri blanc ventilé, à l'abri de la pluie et du soleil direct.
- **Module intérieur** : mesure la température et l'humidité, reçoit les mesures extérieures, applique l'algorithme et pilote la LED. Il est placé dans une pièce de vie.
- **Liaison radio** : ESP-NOW, une liaison directe entre les deux ESP32, sans réseau Wi-Fi à configurer.

## Matériel

| Élément | Choix |
|---|---|
| Microcontrôleurs | NodeMCU-32S (tests), ESP32-C6-DevKitC-1 (système final) |
| Capteur | DHT11 pour les premiers tests, DHT22 proposé pour le système final |
| Interface | LED, buzzer (module intérieur), bouton d'appairage |
| Alimentation | USB (batterie envisagée ensuite) |
| Boîtiers | impression 3D à l'I-Factory |

## Interface utilisateur (module intérieur)

| LED | Signification |
|---|---|
| Verte clignotante | appairage en cours (au démarrage) |
| Rouge | il faut ouvrir la fenêtre |
| Verte | il faut refermer la fenêtre |
| Violette | la fenêtre est signalée ouverte |
| Bleue | problème |

- un bip confirme l'appairage ;
- un appui long sur le bouton active ou coupe le son ;
- un appui court signale que la fenêtre a été ouverte ou fermée.

## Planning

| Semaine | Objectif |
|---|---|
| S1 | Découverte du sujet |
| S2 | Choix de la liaison radio et du matériel |
| S3 | Première utilisation du matériel |
| S4 | Étalonnage, algorithme et formation à l'I-Factory |
| S5 | Boîtier v1 et tests |
| S6 | Optimisation et tests |
| S7 | Vérification et validation, rapport |
| S8 | Soutenance et fin du rapport |

Le suivi des tâches se fait dans le GitHub Project « SIR ».

## Outils

- [PlatformIO](https://platformio.org/) dans VS Code
- Si la carte n'apparaît pas sur un port COM sous Windows, installer le pilote CP210x de Silicon Labs.

## Équipe

Camille, Julien, Ruth, Solène.
