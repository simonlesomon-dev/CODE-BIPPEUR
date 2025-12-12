#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>
#include "encodeur.h"   // pour alertTone

#define BUZZER_PIN 10

inline void buzzer_init() {
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
}

// Petit clic (feedback dans les menus)
inline void buzzer_click() {
  tone(BUZZER_PIN, 2200, 40);
}

// Bip d'alerte standard (utilise alertTone du paramétrage utilisateur)
// 0 = bip double standard
// 1 = urgence (3 bips rapides)
// 2 = petite mélodie
// 3 = muet
inline void buzzer_alert() {
  switch (alertTone) {
    default:
    case 0: // bip double
      tone(BUZZER_PIN, 1500, 120);
      delay(150);
      tone(BUZZER_PIN, 1500, 120);
      delay(150);
      break;

    case 1: // urgent : 3 bips courts
      for (int i = 0; i < 3; ++i) {
        tone(BUZZER_PIN, 2200, 80);
        delay(100);
      }
      break;

    case 2: // petite mélodie montante
      tone(BUZZER_PIN, 1200, 120);
      delay(140);
      tone(BUZZER_PIN, 1600, 120);
      delay(140);
      tone(BUZZER_PIN, 2000, 160);
      delay(180);
      break;

    case 3: // muet
      // rien
      break;
  }
}

// Alerte en fonction de la PRIORITÉ du message reçu (EF6)
// priority: 0=faible, 1=moyenne, 2=haute
// Plus la priorité est haute, plus l'alerte est forte et longue
inline void buzzer_alertPriority(uint8_t priority) {
  // Si muet, ne rien faire
  if (alertTone == 3) return;
  
  switch (priority) {
    case 0: // Priorité FAIBLE - un seul bip court et discret
      tone(BUZZER_PIN, 1000, 80);
      delay(100);
      break;
      
    case 1: // Priorité MOYENNE - deux bips moyens
      tone(BUZZER_PIN, 1500, 120);
      delay(150);
      tone(BUZZER_PIN, 1500, 120);
      delay(150);
      break;
      
    case 2: // Priorité HAUTE - trois bips forts et rapides + mélodie urgente
      for (int i = 0; i < 3; ++i) {
        tone(BUZZER_PIN, 2500, 100);
        delay(120);
      }
      delay(100);
      // Mélodie d'alarme
      tone(BUZZER_PIN, 2000, 150);
      delay(180);
      tone(BUZZER_PIN, 2500, 150);
      delay(180);
      tone(BUZZER_PIN, 2000, 150);
      delay(180);
      break;
      
    default:
      buzzer_alert(); // Fallback sur l'alerte standard
      break;
  }
}

#endif
