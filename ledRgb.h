#ifndef LED_RGB_H
#define LED_RGB_H

#include <Arduino.h>

#define PIN_R 5
#define PIN_G 6
#define PIN_B 9

inline void ledRGB_init() {
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
}

inline void ledRGB_set(int r, int g, int b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

inline void ledRGB_priority(int p) {
  // Intensité réduite (100 au lieu de 255) pour économiser l'énergie sur pile
  if (p == 0)      ledRGB_set(0, 100, 0);   // Vert : faible
  else if (p == 1) ledRGB_set(0, 0, 100);   // Bleu : moyen
  else             ledRGB_set(100, 0, 0);   // Rouge : haute
}

#endif
