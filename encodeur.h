#ifndef ENCODEUR_H
#define ENCODEUR_H

#include <Arduino.h>

// --- EF12 : canal radio sélectionnable ---
int radioChannel = 100;   // canal par défaut

inline void setRadioChannel(int ch) {
  if (ch < 1) ch = 1;
  if (ch > 125) ch = 125;
  radioChannel = ch;
}

// --- EF13 : pseudo utilisateur ---
String userPseudo = "USER";

inline void setUserPseudo(const String &p) {
  String tmp = p;
  if (tmp.length() < 1) return;
  if (tmp.length() > 10) tmp = tmp.substring(0, 10);
  userPseudo = tmp;
}

// --- EF14 : sonorité parmi plusieurs choix ---
// 0=beep double, 1=urgent, 2=melodie, 3=muet
int alertTone = 0;

inline void setAlertTone(int tone) {
  if (tone < 0) tone = 0;
  if (tone > 3) tone = 3;
  alertTone = tone;
}

// EF3 : priorité du message (0=faible,1=moyenne,2=haute)
int msgPriority = 0;

inline void setPriority(int p) {
  if (p < 0) p = 0;
  if (p > 2) p = 2;
  msgPriority = p;
}

#endif
