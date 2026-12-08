//Implémentation lecture DHT, humidité absolue et calibration
#include "capteur.h"
#include <math.h>

static DHT* dht = nullptr;
static float g_offsetTemp = 0.0f;
static float g_offsetHum = 0.0f;
static unsigned long g_totalLectures = 0;
static unsigned long g_erreursLecture = 0;

void initCapteur(uint8_t pin, uint8_t type) {
  if (dht != nullptr) {
    delete dht;
  }
  dht = new DHT(pin, type);
  dht->begin();
}

void definirOffsetsCapteur(float offsetTemp, float offsetHum) {
  g_offsetTemp = offsetTemp;
  g_offsetHum = offsetHum;
}

float calculerHumiditeAbsolue(float temperatureC, float humiditeRel) {
  // Pression de vapeur saturante (formule de Magnus-Tetens, en hPa)
  float psat = 6.112f * expf((17.67f * temperatureC) / (temperatureC + 243.5f));
  // Conversion en masse d'eau par mètre cube d'air (g/m³)
  return (2.167f * humiditeRel * psat) / (temperatureC + 273.15f);
}

MesureCapteur lireCapteur() {
  MesureCapteur mesure = {0.0f, 0.0f, 0.0f, false};

  if (dht == nullptr) {
    return mesure;
  }

  float humBrute = dht->readHumidity();
  float tempBrute = dht->readTemperature();
  g_totalLectures++;

  if (isnan(humBrute) || isnan(tempBrute)) {
    g_erreursLecture++;
    return mesure; // valide reste à false
  }

  mesure.temperature = tempBrute + g_offsetTemp;
  mesure.humiditeRel = constrain(humBrute + g_offsetHum, 0.0f, 100.0f);
  mesure.humiditeAbs = calculerHumiditeAbsolue(mesure.temperature, mesure.humiditeRel);
  mesure.valide = true;

  return mesure;
}

float obtenirTauxErreurCapteur() {
  if (g_totalLectures == 0) {
    return 0.0f;
  }
  return (100.0f * g_erreursLecture) / static_cast<float>(g_totalLectures);
}
