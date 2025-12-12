// Projet BIP BIP - Code principal
// Gestion du bipeur NRF24 avec ecran OLED

#include <Arduino.h>
#include "Buzzer.h"
#include "encodeur.h"
#include "ledRgb.h"
#include "Oled.h"
#include "MenuSystem.h"
#include "nrf.h"

#define BOUTON_SW3 A6

// Les différents écrans possibles
enum Ecran {
  ECRAN_ACCUEIL = 0,
  ECRAN_MENU,
  ECRAN_SAISIE,
  ECRAN_PRIORITE,
  ECRAN_MESSAGE_RECU
};

Ecran ecranActuel = ECRAN_ACCUEIL;

// Pour stocker le message en cours de saisie
const int TAILLE_MSG_MAX = 101;
char bufferSaisie[TAILLE_MSG_MAX];

// Dernier message recu
FullMessage dernierMsgRecu;
bool msgRecu = false;
bool nrfPret = false;

// Detection appui sur SW3
bool sw3Appuye() {
  static bool etatPrecedent = false;
  static bool dejaSignale = false;
  static unsigned long dernierChangement = 0;

  int valeur = analogRead(BOUTON_SW3);
  bool appuye = (valeur < 200);
  unsigned long maintenant = millis();

  if (appuye != etatPrecedent) {
    etatPrecedent = appuye;
    dernierChangement = maintenant;
  }

  bool front = false;
  if ((maintenant - dernierChangement) > 50) {
    if (etatPrecedent && !dejaSignale) {
      front = true;
    }
    dejaSignale = etatPrecedent;
  }
  return front;
}

// Affiche l'ecran d'accueil
void afficherAccueil() {
  char ligne[32];

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.firstPage();
  do {
    u8g2.drawStr(0, 10, "Bipeur NRF24");

    snprintf(ligne, sizeof(ligne), "Pseudo : %.10s", userPseudo.c_str());
    u8g2.drawStr(0, 24, ligne);

    snprintf(ligne, sizeof(ligne), "Canal  : %d", radioChannel);
    u8g2.drawStr(0, 38, ligne);

    u8g2.drawStr(0, 58, "Push ou SW3 = menu");
  } while (u8g2.nextPage());
}

// Gere les interactions sur l'ecran d'accueil
void gererAccueil() {
  static int dernierBouton = HIGH;
  static unsigned long antiRebond = 0;

  int bouton = digitalRead(2);
  unsigned long maintenant = millis();

  if (bouton != dernierBouton) {
    antiRebond = maintenant;
    dernierBouton = bouton;
  }

  // Si on appuie sur le bouton encodeur
  if ((maintenant - antiRebond) > 200 && bouton == LOW) {
    drawMenu();
    ecranActuel = ECRAN_MENU;
  }

  // Ou sur SW3
  if (sw3Appuye()) {
    drawMenu();
    ecranActuel = ECRAN_MENU;
  }
}

// Affiche un message recu avec scroll (decalage en nombre de lignes)
void afficherMsgRecu(const FullMessage &msg, int decalage = 0) {
  const char* txtPrio = (msg.priority == 0) ? "Faible" :
                        (msg.priority == 1) ? "Moyenne" : "Haute";

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.firstPage();
  do {
    char ligne[32];

    snprintf(ligne, sizeof(ligne), "De: %.10s", msg.pseudo);
    u8g2.drawStr(0, 10, ligne);

    snprintf(ligne, sizeof(ligne), "Prio: %s", txtPrio);
    u8g2.drawStr(0, 20, ligne);

    u8g2.drawHLine(0, 22, 128);

    // Affiche le texte du message avec decalage
    int y = 34;
    int numLigne = 0;
    const char* p = msg.texte;
    while (*p) {
      char ligneTexte[22];
      int i = 0;
      while (*p && *p != '\n' && i < 21) {
        ligneTexte[i++] = *p++;
      }
      ligneTexte[i] = '\0';
      if (*p == '\n') p++;
      
      // Affiche seulement les lignes apres le decalage
      if (numLigne >= decalage && y < 54) {
        u8g2.drawStr(0, y, ligneTexte);
        y += 10;
      }
      numLigne++;
    }

  } while (u8g2.nextPage());
}

// Gere l'ecran de message recu (buzzer en boucle + scroll auto)
void gererMsgRecu() {
  static int dernierBouton = HIGH;
  static int dernierEncodeur = HIGH;
  static unsigned long antiRebond = 0;
  static unsigned long dernierBip = 0;
  static unsigned long dernierScroll = 0;
  static bool bipActif = true;
  static int decalage = 0;
  static int nbLignesTotal = 0;
  static bool scrollAuto = true;

  // Calculer le nombre de lignes du message (une seule fois)
  if (nbLignesTotal == 0) {
    const char* p = dernierMsgRecu.texte;
    while (*p) {
      int i = 0;
      while (*p && *p != '\n' && i < 21) { p++; i++; }
      if (*p == '\n') p++;
      nbLignesTotal++;
    }
  }

  int bouton = digitalRead(2);
  int encodeurA = digitalRead(3);
  int encodeurB = digitalRead(4);
  unsigned long maintenant = millis();

  // Scroll manuel avec l'encodeur
  if (encodeurA != dernierEncodeur && encodeurA == LOW) {
    scrollAuto = false;  // Desactive le scroll auto si on touche l'encodeur
    if (encodeurB == LOW) {
      decalage++;
    } else {
      decalage--;
    }
    if (decalage < 0) decalage = 0;
    if (decalage > nbLignesTotal - 2) decalage = nbLignesTotal - 2;
    if (decalage < 0) decalage = 0;
    afficherMsgRecu(dernierMsgRecu, decalage);
  }
  dernierEncodeur = encodeurA;

  // Scroll automatique toutes les 2 secondes si message long
  if (scrollAuto && nbLignesTotal > 2 && (maintenant - dernierScroll > 2000)) {
    dernierScroll = maintenant;
    decalage++;
    if (decalage > nbLignesTotal - 2) {
      decalage = 0;  // Retour au debut
    }
    afficherMsgRecu(dernierMsgRecu, decalage);
  }

  if (bouton != dernierBouton) {
    antiRebond = maintenant;
    dernierBouton = bouton;
  }

  bool acquitte = false;
  if ((maintenant - antiRebond) > 200 && bouton == LOW) {
    acquitte = true;
  }
  if (sw3Appuye()) {
    acquitte = true;
  }

  if (acquitte) {
    // On arrete tout
    noTone(BUZZER_PIN);
    bipActif = false;
    ledRGB_set(0, 0, 0);
    afficherAccueil();
    ecranActuel = ECRAN_ACCUEIL;
    dernierBip = 0;
    bipActif = true;
    // Reset scroll pour le prochain message
    decalage = 0;
    nbLignesTotal = 0;
    scrollAuto = true;
  } else {
    // LED selon priorite
    ledRGB_priority(dernierMsgRecu.priority);
    
    // Joue la sonnerie configuree toutes les 2 secondes
    // (utilise alertTone: Bip, Urgent, Melodie ou Mute)
    if (bipActif && (maintenant - dernierBip > 2000)) {
      dernierBip = maintenant;
      buzzer_alert();  // Joue la sonnerie choisie dans les reglages
    }
  }
}

// Affiche l'ecran de choix de priorite
void afficherChoixPriorite() {
  const char* labels[3] = { "Faible", "Moyenne", "Haute" };

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.firstPage();
  do {
    u8g2.drawStr(0, 10, "Priorite du msg");

    for (int i = 0; i < 3; ++i) {
      int y = 24 + i * 10;
      if (i == msgPriority) {
        u8g2.drawStr(0, y, ">");
      }
      u8g2.drawStr(8, y, labels[i]);
    }

    u8g2.drawStr(0, 60, "Push/SW3=envoi");
  } while (u8g2.nextPage());
}

// Gere la saisie du message ou pseudo
void gererSaisie() {
  // SW3 = annuler
  if (sw3Appuye()) {
    memset(bufferSaisie, 0, sizeof(bufferSaisie));
    keyboard_encoder_reset();
    drawMenu();
    ecranActuel = ECRAN_MENU;
    return;
  }

  // Clavier virtuel
  if (keyboard_encoder_poll(bufferSaisie, TAILLE_MSG_MAX)) {
    if (composeTarget == 1) {
      // C'etait le pseudo
      setUserPseudo(String(bufferSaisie));
      saveSettings();
      afficherAccueil();
      ecranActuel = ECRAN_ACCUEIL;
    } else {
      // C'etait un message, on passe au choix de priorite
      ecranActuel = ECRAN_PRIORITE;
      afficherChoixPriorite();
    }
  }
}

// Gere le choix de priorite et l'envoi
void gererPriorite() {
  static int dernierClk = HIGH;
  static int dernierBouton = HIGH;
  static unsigned long antiRebond = 0;

  int clk = digitalRead(3);
  int dt = digitalRead(4);

  // Tourner = changer priorite
  if (clk != dernierClk && clk == LOW) {
    int sens = (dt != clk) ? 1 : -1;
    msgPriority += sens;
    if (msgPriority < 0) msgPriority = 2;
    if (msgPriority > 2) msgPriority = 0;
    afficherChoixPriorite();
  }
  dernierClk = clk;

  int bouton = digitalRead(2);
  unsigned long maintenant = millis();
  if (bouton != dernierBouton) {
    antiRebond = maintenant;
    dernierBouton = bouton;
  }

  bool envoyer = false;
  if ((maintenant - antiRebond) > 200 && bouton == LOW) {
    envoyer = true;
  }
  if (sw3Appuye()) {
    envoyer = true;
  }

  if (envoyer) {
    // On eteint tout avant d'envoyer
    ledRGB_set(0, 0, 0);
    noTone(BUZZER_PIN);
    
    afficherTexte("Preparation...");
    delay(30);
    
    // Init du NRF24
    bool ok = nrf_init(false);
    if (!ok) {
      afficherTexte("Radio KO");
      delay(1200);
      afficherAccueil();
      ecranActuel = ECRAN_ACCUEIL;
      return;
    }
    
    // Prepare le message
    FullMessage msg;
    memset(&msg, 0, sizeof(msg));
    strncpy(msg.pseudo, userPseudo.c_str(), sizeof(msg.pseudo) - 1);
    strncpy(msg.texte, bufferSaisie, sizeof(msg.texte) - 1);
    msg.priority = (uint8_t)msgPriority;

    afficherTexte("Envoi...");
    delay(20);
    
    ok = nrf_sendFull(msg);
    if (ok) {
      afficherTexte("Envoye!");
      buzzer_alert();
    } else {
      afficherTexte("Echec envoi");
    }
    delay(1200);
    afficherAccueil();
    ecranActuel = ECRAN_ACCUEIL;
  }
}

void setup() {
  Serial.begin(9600);
  delay(50);

  buzzer_init();
  ledRGB_init();

  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(4, INPUT_PULLUP);
  pinMode(BOUTON_SW3, INPUT);

  initOLED();
  keyboard_encoder_init(3, 4, 2);

  loadSettings();

  memset(bufferSaisie, 0, sizeof(bufferSaisie));

  afficherAccueil();
  
  // Init du NRF24 pour la reception
  nrfPret = nrf_init(true);
}

void loop() {
  // Verifier si on a recu un message
  if (nrfPret && nrf_receiveFull(dernierMsgRecu)) {
    msgRecu = true;
    ledRGB_priority(dernierMsgRecu.priority);
    buzzer_alertPriority(dernierMsgRecu.priority);
    afficherMsgRecu(dernierMsgRecu);
    ecranActuel = ECRAN_MESSAGE_RECU;
  }

  // Machine a etats
  switch (ecranActuel) {
    case ECRAN_ACCUEIL:
      gererAccueil();
      break;

    case ECRAN_MENU: {
      int nouvelEtat = runMenuLogic(ECRAN_MENU, ECRAN_SAISIE, ECRAN_ACCUEIL);
      ecranActuel = (Ecran)nouvelEtat;

      if (ecranActuel == ECRAN_ACCUEIL) {
        afficherAccueil();
      } else if (ecranActuel == ECRAN_SAISIE) {
        memset(bufferSaisie, 0, sizeof(bufferSaisie));
        keyboard_encoder_reset();
        keyboard_draw("", bufferSaisie, 0, 0);
      }
      break;
    }

    case ECRAN_SAISIE:
      gererSaisie();
      break;

    case ECRAN_PRIORITE:
      gererPriorite();
      break;

    case ECRAN_MESSAGE_RECU:
      gererMsgRecu();
      break;
  }
}
