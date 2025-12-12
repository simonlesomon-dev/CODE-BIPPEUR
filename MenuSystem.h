// Systeme de menu pour les reglages
#ifndef MENU_SYSTEM_H
#define MENU_SYSTEM_H

#include <Arduino.h>
#include <EEPROM.h>
#include "Oled.h"
#include "encodeur.h"
#include "Buzzer.h"

// Les options du menu
#define NB_OPTIONS 5
const char* optionsMenu[NB_OPTIONS] = {
  "Ecrire Message",
  "Canal Radio",
  "Pseudo",
  "Type Sonnerie",
  "Retour"
};

int indexMenu = 0;
bool modeEdition = false;
int composeTarget = 0;  // 0 = message, 1 = pseudo

// Adresses EEPROM
const int ADDR_EEPROM = 0;
const byte SIGNATURE_EEPROM = 0x42;

// Sauvegarde les parametres
inline void saveSettings() {
  EEPROM.update(ADDR_EEPROM, SIGNATURE_EEPROM);
  EEPROM.put(ADDR_EEPROM + 1, radioChannel);
  EEPROM.put(ADDR_EEPROM + 3, alertTone);

  char pseudoBuf[11];
  memset(pseudoBuf, 0, sizeof(pseudoBuf));
  strncpy(pseudoBuf, userPseudo.c_str(), sizeof(pseudoBuf) - 1);
  EEPROM.put(ADDR_EEPROM + 5, pseudoBuf);
}

// Charge les parametres
inline void loadSettings() {
  byte sig = 0;
  EEPROM.get(ADDR_EEPROM, sig);
  if (sig == SIGNATURE_EEPROM) {
    EEPROM.get(ADDR_EEPROM + 1, radioChannel);
    EEPROM.get(ADDR_EEPROM + 3, alertTone);
    char pseudoBuf[11];
    EEPROM.get(ADDR_EEPROM + 5, pseudoBuf);
    if (pseudoBuf[0] != '\0') setUserPseudo(String(pseudoBuf));
  } else {
    // Valeurs par defaut
    radioChannel = 100;
    alertTone = 0;
    setUserPseudo("USER");
    saveSettings();
  }
}

// Affiche le menu
inline void drawMenu() {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.firstPage();
  do {
    u8g2.drawStr(0, 10, "--- MENU REGLAGES ---");
    u8g2.drawHLine(0, 12, 128);

    for (int i = 0; i < NB_OPTIONS; ++i) {
      int y = 24 + i * 10;
      if (i == indexMenu) {
        u8g2.drawStr(0, y, ">");
      }
      u8g2.drawStr(8, y, optionsMenu[i]);

      char buf[22];

      if (i == 1) {
        // Canal radio
        snprintf(buf, sizeof(buf), ": %d", radioChannel);
        u8g2.drawStr(80, y, buf);
      } else if (i == 2) {
        // Pseudo
        snprintf(buf, sizeof(buf), ": %.10s", userPseudo.c_str());
        u8g2.drawStr(80, y, buf);
      } else if (i == 3) {
        // Sonnerie
        const char* s = "Bip";
        if (alertTone == 1) s = "Urgent";
        else if (alertTone == 2) s = "Melodie";
        else if (alertTone == 3) s = "Mute";
        snprintf(buf, sizeof(buf), ": %s", s);
        u8g2.drawStr(80, y, buf);
      }
    }
  } while (u8g2.nextPage());
}

// Gere la logique du menu
inline int runMenuLogic(int etatActuel, int etatSaisie, int etatAccueil) {
  static int dernierClk = HIGH;
  static unsigned long antiRebond = 0;

  int clk = digitalRead(3);
  int dt = digitalRead(4);

  // Rotation
  if (clk != dernierClk && clk == LOW) {
    int sens = (dt != clk) ? 1 : -1;

    if (modeEdition) {
      if (indexMenu == 1) {
        // Canal
        radioChannel += sens;
        if (radioChannel > 125) radioChannel = 1;
        if (radioChannel < 1) radioChannel = 125;
      } else if (indexMenu == 3) {
        // Sonnerie
        alertTone += sens;
        if (alertTone > 3) alertTone = 0;
        if (alertTone < 0) alertTone = 3;
        if (alertTone != 3) buzzer_alert();
      }
    } else {
      // Navigation dans le menu
      indexMenu += sens;
      if (indexMenu < 0) indexMenu = NB_OPTIONS - 1;
      if (indexMenu >= NB_OPTIONS) indexMenu = 0;
    }

    drawMenu();
  }
  dernierClk = clk;

  // Bouton
  if (digitalRead(2) == LOW) {
    if ((millis() - antiRebond) > 200) {
      antiRebond = millis();

      if (indexMenu == 0) {
        // Ecrire message
        composeTarget = 0;
        return etatSaisie;
      } else if (indexMenu == 2) {
        // Pseudo
        composeTarget = 1;
        return etatSaisie;
      } else if (indexMenu == 4) {
        // Retour
        saveSettings();
        return etatAccueil;
      } else {
        // Canal ou Sonnerie = bascule edition
        modeEdition = !modeEdition;
        if (!modeEdition) saveSettings();
        drawMenu();
      }
    }
  }

  return etatActuel;
}

#endif
