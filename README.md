# Acquisition Température & Humidité — `feat/acquisition-dht11`

Brique d'acquisition unitaire du projet **4TC SIR** (assistant d'aération automatisé).  
Ce module assure la lecture de la température et de l'humidité relative via un capteur **DHT11** connecté à un **ESP32**, compilé sous **PlatformIO (VS Code)**.

---

## 1. Matériel et câblage

### Composants utilisés
* **Microcontrôleur :** NodeMCU ESP-32S (`esp32dev`)
* **Capteur :** Module DFRobot DHT11 V2 (3 broches, résistance de tirage *pull-up* intégrée sur le PCB)

### Correspondance des broches

| Fil (DHT11 V2) | Broche capteur | Broche ESP-32S | Rôle |
| :--- | :--- | :--- | :--- |
| **Rouge** | `VCC` (`+`) | `3V3` | Alimentation 3,3 V |
| **Noir** | `GND` (`-`) | `GND` | Masse commune |
| **Vert** | `DATA` (`D`) | `P4` (`GPIO 4`) | Signal numérique (protocole 1-Wire propriétaire) |

> **Note :** En cas d'utilisation d'un capteur DHT11 nu à 4 broches (sans circuit imprimé), ajouter une résistance de tirage de **4,7 kΩ à 10 kΩ** entre `3V3` et `DATA`.

---

## 2. Configuration PlatformIO (`platformio.ini`)

Le projet utilise le framework **Arduino** avec un moniteur série configuré à **115200 bauds** :

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    adafruit/DHT sensor library @ ^1.4.6
    adafruit/Adafruit Unified Sensor @ ^1.1.14
```

---

## 3. Fonctionnement du code (`src/main.cpp`)

* **Échantillonnage non bloquant :** Cadencement via `millis()` toutes les **2000 ms** (période minimale imposée par le DHT11) afin de ne pas bloquer la future réception radio ESP-NOW ni le pilotage des LEDs.
* **Vérification d'intégrité :** Contrôle systématique des valeurs retournées via `isnan()` pour signaler les erreurs de lecture ou de câblage.
* **Grandeurs mesurées :** Humidité relative (`%`), température (`°C` et `°F`) et indice de chaleur (`°C`).

### Exemple de sortie sur le Moniteur Série (`115200 bauds`)

```text
Initialisation du capteur DHT11...
Humidite : 46.0 %  |  Temperature : 21.0 °C (69.8 °F)  |  Ressenti : 20.5 °C
```

---

## 4. Avancement et protocoles de test

- [x] Câblage et validation de la lecture DHT11 sur ESP32
- [x] Structuration du projet sous PlatformIO et mise en ligne sur `feat/acquisition-dht11`
- [ ] **Fiabilité & échantillonnage :** Mesurer le taux d'erreur de lecture en continu et comparer la résolution avec le DHT22
- [ ] **Inertie thermique :** Mesurer la constante de temps `τ` (63 % de la variation) et le temps de stabilisation (95 %) lors d'un passage intérieur ↔ extérieur
- [ ] **Étalonnage croisé (Niveaux 1 & 2) :** Relever deux capteurs côte à côte pour déterminer l'offset statique (`δT`, `δRH`) et vérifier sa stabilité selon la température
- [ ] **Évolution algorithmique :** Ajouter le calcul de l'humidité absolue (`g/m³`, formule de Magnus) avant fusion vers `dev`