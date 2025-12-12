// Gestion de l'ecran OLED et du clavier virtuel
#ifndef OLED_H
#define OLED_H

#include <Arduino.h>
#include <U8g2lib.h>

#define LARGEUR_ECRAN 128
#define HAUTEUR_ECRAN 64

// L'ecran est cree dans OledDriver.cpp
extern U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2;

// Init de l'ecran
inline void initOLED() {
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "OLED OK");
  u8g2.sendBuffer();
  delay(200);
}

// Affiche un texte simple
inline void afficherTexte(const char* texte) {
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.firstPage();
  do {
    u8g2.drawStr(0, 10, texte);
  } while (u8g2.nextPage());
}

// === CLAVIER VIRTUEL ===
// 7 lignes : majuscules, minuscules, chiffres et ponctuation
// Le dernier caractere '*' sera affiche comme un carre = ENVOI

static const char* TOUCHES[7] = {
  "ABCDEFGHIJ",
  "KLMNOPQRST",
  "UVWXYZabcd",
  "efghijklmn",
  "opqrstuvwx",
  "yz01234567",
  "89 .,-!?_*"   // * = bouton envoi
};

static const int NB_LIGNES = 7;
static const int NB_COLONNES = 10;

// Variables pour le clavier
static int ligneSelect = 0;
static int colonneSelect = 0;
static int positionBuffer = 0;
static char* bufferClavier = nullptr;
static int tailleMaxBuffer = 0;
static int dernierA = HIGH;
static int etatBouton = HIGH;
static unsigned long antiRebondClavier = 0;
static unsigned long tempsAppui = 0;

// Dessine le clavier a l'ecran
inline void dessinerClavier(const char* buffer) {
  u8g2.setFont(u8g2_font_5x7_tf);  // Police petite pour 7 lignes
  u8g2.firstPage();
  do {
    // Les touches (7 lignes, espacement 8px)
    for (int l = 0; l < NB_LIGNES; ++l) {
      for (int c = 0; c < NB_COLONNES; ++c) {
        int x = c * 12 + 2;
        int y = 7 + l * 8;  // Espacement reduit pour 7 lignes
        char touche = TOUCHES[l][c];
        
        bool estBoutonEnvoi = (touche == '*');
        
        if (l == ligneSelect && c == colonneSelect) {
          // Touche selectionnee (cadre autour)
          if (estBoutonEnvoi) {
            // Carre pour envoi
            u8g2.drawFrame(x - 2, y - 7, 10, 9);
            u8g2.drawStr(x + 1, y - 1, ">");
          } else {
            // Cadre autour de la lettre selectionnee
            u8g2.drawFrame(x - 2, y - 7, 10, 9);
            char txt[2] = { touche, '\0' };
            u8g2.drawStr(x, y, txt);
          }
        } else {
          if (estBoutonEnvoi) {
            // Petit carre pour le bouton envoi
            u8g2.drawFrame(x - 1, y - 6, 8, 7);
            u8g2.drawStr(x + 1, y - 1, ">");
          } else {
            char txt[2] = { touche, '\0' };
            u8g2.drawStr(x, y, txt);
          }
        }
      }
    }

    // Le texte saisi en bas
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(0, 62, ">");
    // Affiche les 18 derniers caracteres si le buffer est long
    int len = strlen(buffer);
    if (len > 18) {
      u8g2.drawStr(8, 62, buffer + len - 18);
    } else {
      u8g2.drawStr(8, 62, buffer);
    }
  } while (u8g2.nextPage());
}

inline void keyboard_encoder_init(int pinA = 3, int pinB = 4, int pinBtn = 2) {
  pinMode(pinA, INPUT_PULLUP);
  pinMode(pinB, INPUT_PULLUP);
  pinMode(pinBtn, INPUT_PULLUP);
  dernierA = digitalRead(pinA);
}

inline void keyboard_encoder_reset() {
  bufferClavier = nullptr;
  tailleMaxBuffer = 0;
  positionBuffer = 0;
  ligneSelect = 0;
  colonneSelect = 0;
  tempsAppui = 0;
}

// Retourne 1 si saisie terminee (* ou appui long)
inline int keyboard_encoder_poll(char* buffer, int tailleMax) {
  if (!buffer || tailleMax <= 0) return 1;

  // Nouveau buffer = on reset
  if (bufferClavier != buffer) {
    bufferClavier = buffer;
    tailleMaxBuffer = tailleMax;
    bufferClavier[0] = '\0';
    positionBuffer = 0;
    ligneSelect = 0;
    colonneSelect = 0;
    dessinerClavier(bufferClavier);
  }

  int A = digitalRead(3);
  int B = digitalRead(4);

  // Rotation de l'encodeur
  if (A != dernierA) {
    if (A == LOW) {
      int index = ligneSelect * NB_COLONNES + colonneSelect;
      if (B == LOW) index++; else index--;
      if (index < 0) index = NB_LIGNES * NB_COLONNES - 1;
      if (index >= NB_LIGNES * NB_COLONNES) index = 0;
      ligneSelect = index / NB_COLONNES;
      colonneSelect = index % NB_COLONNES;
    }
    dernierA = A;
    dessinerClavier(bufferClavier);
  }

  // Bouton
  int bouton = digitalRead(2);
  unsigned long maintenant = millis();
  if (bouton != etatBouton) {
    antiRebondClavier = maintenant;
    etatBouton = bouton;
  }

  if ((maintenant - antiRebondClavier) > 50) {
    if (etatBouton == LOW) {
      if (tempsAppui == 0) tempsAppui = maintenant;
    } else {
      if (tempsAppui != 0) {
        unsigned long duree = maintenant - tempsAppui;
        if (duree >= 800) {
          // Appui long = fin de saisie
          tempsAppui = 0;
          return 1;
        } else {
          // Appui court = ajoute la touche
          char touche = TOUCHES[ligneSelect][colonneSelect];

          // * = bouton envoi
          if (touche == '*') {
            tempsAppui = 0;
            return 1;
          }

          // Ajoute le caractere
          if (positionBuffer < tailleMaxBuffer - 1) {
            bufferClavier[positionBuffer++] = touche;
            bufferClavier[positionBuffer] = '\0';
          }

          // Passe a la touche suivante
          int index = ligneSelect * NB_COLONNES + colonneSelect;
          index = (index + 1) % (NB_LIGNES * NB_COLONNES);
          ligneSelect = index / NB_COLONNES;
          colonneSelect = index % NB_COLONNES;

          dessinerClavier(bufferClavier);
          tempsAppui = 0;
        }
      }
    }
  }

  return 0;
}

// Pour compatibilite
inline void keyboard_draw(const char*, const char* buf, int l, int c) {
  ligneSelect = l;
  colonneSelect = c;
  dessinerClavier(buf);
}

#endif
