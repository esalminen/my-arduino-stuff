/*
  3x NTC Lämpötila - Kalibroitu & Suodatettu
  
  Kytkentä: A0, A1, A2
  Ominaisuudet:
  - Digitaalinen suodatus
  - Anturikohtainen kalibrointi (Offset)
  - Serial Plotter -yhteensopiva tulostus
*/

// --- ASETUKSET ---
const int SENSOR_COUNT = 3;
const int sensorPins[SENSOR_COUNT] = {A0, A1, A2};

// --- KALIBROINTI (TÄRKEÄ) ---
// Syötä tähän korjausarvot asteina (°C).
// Esim: {0.0, -0.5, 1.2} vähentää kakkosesta 0.5 astetta ja lisää kolmoseen 1.2.
float calibrationOffsets[SENSOR_COUNT] = {-2.44, -2.265, -2.35}; 

// Suodatus (Pienempi = tasaisempi)
const float FILTER_FREQ_HZ = 0.2; 

// NTC Parametrit
const float seriesR = 10000.0;
const float beta = 3390.0;
const float r0 = 10000.0;
const float t0 = 298.15;

// --- MUUTTUJAT ---
float filteredADC[SENSOR_COUNT]; 
unsigned long lastPrintTime = 0;
unsigned long lastSampleTime = 0;

void setup() {
  Serial.begin(9600);
  
  // Alustetaan suodatin
  for (int i = 0; i < SENSOR_COUNT; i++) {
    filteredADC[i] = analogRead(sensorPins[i]);
  }
}

void loop() {
  unsigned long currentTime = millis();

  // 1. MITTAUS JA SUODATUS (10ms välein)
  if (currentTime - lastSampleTime >= 10) {
    float dt = (currentTime - lastSampleTime) / 1000.0;
    lastSampleTime = currentTime;

    float rc = 1.0 / (2.0 * 3.14159 * FILTER_FREQ_HZ);
    float alpha = dt / (rc + dt);

    for (int i = 0; i < SENSOR_COUNT; i++) {
      int rawValue = analogRead(sensorPins[i]);
      filteredADC[i] = (alpha * (float)rawValue) + ((1.0 - alpha) * filteredADC[i]);
    }
  }

  // 2. LASKENTA JA TULOSTUS (100ms välein)
  if (currentTime - lastPrintTime >= 100) {
    lastPrintTime = currentTime;

    for (int i = 0; i < SENSOR_COUNT; i++) {
      // Muunnetaan lämpötilaksi
      float rawTemp = convertToCelsius(filteredADC[i]);
      
      // Lisätään kalibrointikorjaus
      float finalTemp = rawTemp + calibrationOffsets[i];
      
      // Tulostus Serial Plotterille (S1:24.5 S2:24.6 ...)
      Serial.print("S");
      Serial.print(i + 1);
      Serial.print(":");
      Serial.print(finalTemp);
      
      if (i < SENSOR_COUNT - 1) Serial.print(" "); 
    }
    Serial.println(); 
  }
}

float convertToCelsius(float adcVal) {
  if (adcVal <= 0.1 || adcVal >= 1022.9) return 0.0;

  float ntcResistance = seriesR * (adcVal / (1023.0 - adcVal));
  float tempKelvin = 1.0 / ( (1.0 / t0) + (1.0 / beta) * log(ntcResistance / r0) );
  return tempKelvin - 273.15;
}