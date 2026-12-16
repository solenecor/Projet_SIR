// Test du montage : DHT11 + LED + buzzer + bouton sur ESP32
// Ouvrir le moniteur série à 115200 bauds et suivre les instructions.
//
// Câblage attendu :
//   DHT11  : + -> 3V3, - -> GND, S -> GPIO 4
//   LED    : GPIO 25 -> résistance 220 ohms -> patte longue ; patte courte -> GND
//   Buzzer : + -> GPIO 26 ; autre patte -> GND
//   Bouton : une patte -> GPIO 27 ; patte en diagonale -> GND

#include <Arduino.h>
#include <DHT.h>

#define PIN_DHT    4
#define PIN_LED    25
#define PIN_BUZZER 26
#define PIN_BTN    27

DHT dht(PIN_DHT, DHT11);

bool okDht = false;
bool okBouton = false;

void bip(int ms) {
  digitalWrite(PIN_BUZZER, HIGH);
  delay(ms);
  digitalWrite(PIN_BUZZER, LOW);
}

void titre(const char *t) {
  Serial.println();
  Serial.println("----------------------------------------");
  Serial.println(t);
  Serial.println("----------------------------------------");
}

// 1. LED : 3 clignotements
void testLed() {
  titre("TEST 1/4 : LED");
  Serial.println("La LED doit clignoter 3 fois.");
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_LED, HIGH); delay(400);
    digitalWrite(PIN_LED, LOW);  delay(400);
  }
  Serial.println("-> Si elle n'a pas clignote : verifier le sens de la LED");
  Serial.println("   (patte longue cote GPIO 25) et la resistance.");
}

// 2. Buzzer : 2 bips
void testBuzzer() {
  titre("TEST 2/4 : BUZZER");
  Serial.println("Le buzzer doit faire 2 bips.");
  bip(200); delay(300); bip(200);
  Serial.println("-> Juste un petit clic ? Buzzer passif : remplacer bip()");
  Serial.println("   par tone(PIN_BUZZER, 2000, 200).");
  Serial.println("-> Rien du tout ? Verifier le sens (+ sur GPIO 26).");
}

// 3. DHT11 : 5 lectures
void testDht() {
  titre("TEST 3/4 : CAPTEUR DHT11");
  int reussites = 0;
  for (int i = 1; i <= 5; i++) {
    delay(2000);  // le DHT11 a besoin de 2 s entre deux lectures
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
      Serial.printf("Lecture %d : ERREUR\n", i);
    } else {
      Serial.printf("Lecture %d : %.1f C ; %.0f %%HR\n", i, t, h);
      if (t > -10 && t < 50 && h > 5 && h < 100) reussites++;
    }
  }
  okDht = (reussites >= 4);
  if (okDht) {
    Serial.println("-> DHT11 OK. Soufflez dessus : l'humidite doit monter (test continu).");
  } else {
    Serial.println("-> DHT11 KO : verifier +/-/S et que le signal est bien sur GPIO 4.");
  }
}

// 4. Bouton : appuyer dans les 10 s
void testBouton() {
  titre("TEST 4/4 : BOUTON");
  Serial.println("Appuyez sur le bouton dans les 10 secondes...");
  unsigned long t0 = millis();
  while (millis() - t0 < 10000) {
    if (digitalRead(PIN_BTN) == LOW) {
      okBouton = true;
      break;
    }
    delay(10);
  }
  if (okBouton) {
    Serial.println("-> Bouton OK.");
    bip(80);
  } else {
    Serial.println("-> Aucun appui detecte : verifier que les fils sont sur deux");
    Serial.println("   pattes en DIAGONALE (GPIO 27 et GND).");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // laisse le temps d'ouvrir le moniteur série
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  dht.begin();

  titre("TEST DU MONTAGE - DEBUT");
  testLed();
  testBuzzer();
  testDht();
  testBouton();

  titre("BILAN");
  Serial.println("LED     : a verifier visuellement");
  Serial.println("Buzzer  : a verifier a l'oreille");
  Serial.printf("DHT11   : %s\n", okDht ? "OK" : "KO");
  Serial.printf("Bouton  : %s\n", okBouton ? "OK" : "KO");
  Serial.println();
  Serial.println("Mode continu : mesure toutes les 2 s ;");
  Serial.println("appui sur le bouton = LED allumee + bip.");
}

// Mode continu après les tests
void loop() {
  static unsigned long derniereMesure = 0;

  bool appui = (digitalRead(PIN_BTN) == LOW);
  digitalWrite(PIN_LED, appui ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, appui ? HIGH : LOW);

  if (millis() - derniereMesure > 2000) {
    derniereMesure = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) Serial.println("DHT11 : erreur de lecture");
    else Serial.printf("%.1f C ; %.0f %%HR\n", t, h);
  }
  delay(10);
}