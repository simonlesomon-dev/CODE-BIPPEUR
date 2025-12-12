// Gestion du module NRF24 pour la communication radio
#ifndef NRF24_MODULE_H
#define NRF24_MODULE_H

#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include "encodeur.h"

#define PIN_CE 7
#define PIN_CSN 8

RF24 radio(PIN_CE, PIN_CSN);

// Structure pour un message complet
struct FullMessage {
  char pseudo[11];    // 10 caracteres + '\0'
  char texte[101];    // 100 caracteres max
  uint8_t priority;   // 0, 1 ou 2
};

// Trame radio de 32 octets max
struct TrameRadio {
  uint8_t idMessage;
  uint8_t flags;        // bit0 = premier, bit1 = dernier
  uint8_t priorite;
  uint8_t indexChunk;
  char pseudo[10];
  char texte[18];
};

// Adresse du pipe (commune aux deux bipeurs)
const byte adressePipe[6] = "BIPBP";
static int canalConfigure = -1;

// Init du module NRF24
inline bool nrf_init(bool modeEcoute = true) {
  SPI.begin();
  pinMode(10, OUTPUT);
  delay(10);
  
  if (!radio.begin()) {
    return false;
  }
  delay(5);
  
  if (!radio.isChipConnected()) {
    return false;
  }

  canalConfigure = radioChannel;
  radio.setChannel(canalConfigure);
  radio.setPALevel(RF24_PA_MIN);
  radio.setDataRate(RF24_250KBPS);
  radio.setAutoAck(false);
  radio.setPayloadSize(sizeof(TrameRadio));
  
  radio.openWritingPipe(adressePipe);
  radio.openReadingPipe(1, adressePipe);

  delay(5);

  if (modeEcoute) {
    radio.startListening();
  } else {
    radio.stopListening();
  }
  
  delay(5);
  return true;
}

// Met a jour le canal si on l'a change dans les reglages
inline void nrf_updateChannel() {
  if (canalConfigure != radioChannel) {
    radio.stopListening();
    delay(5);
    radio.setChannel(radioChannel);
    canalConfigure = radioChannel;
    radio.startListening();
    delay(5);
  }
}

// Envoie un message (peut etre fragmente si trop long)
inline bool nrf_sendFull(const FullMessage &msg) {
  if (msg.texte[0] == '\0') {
    return false;
  }

  size_t longueur = strlen(msg.texte);
  if (longueur > 100) longueur = 100;

  static uint8_t prochainId = 1;
  uint8_t idMsg = prochainId++;
  if (prochainId == 0) prochainId = 1;

  radio.stopListening();
  delay(2);

  size_t position = 0;
  uint8_t numChunk = 0;

  while (position < longueur) {
    TrameRadio trame;
    memset(&trame, 0, sizeof(trame));

    trame.idMessage = idMsg;
    trame.flags = 0;
    trame.priorite = msg.priority;
    trame.indexChunk = numChunk;

    strncpy(trame.pseudo, msg.pseudo, sizeof(trame.pseudo) - 1);

    size_t reste = longueur - position;
    size_t tailleChunk = (reste > sizeof(trame.texte)) ? sizeof(trame.texte) : reste;
    memcpy(trame.texte, msg.texte + position, tailleChunk);

    if (numChunk == 0) trame.flags |= 0x01;
    if (position + tailleChunk >= longueur) trame.flags |= 0x02;

    radio.write(&trame, sizeof(trame));
    delay(2);

    position += tailleChunk;
    ++numChunk;
  }

  radio.startListening();
  delay(2);

  return true;
}

// Recoit et reassemble les messages fragmentes
inline bool nrf_receiveFull(FullMessage &msgRecu) {
  nrf_updateChannel();

  static bool enCours = false;
  static uint8_t idEnCours = 0;
  static size_t longueurTexte = 0;
  static FullMessage* destination = nullptr;

  bool messageComplet = false;

  while (radio.available()) {
    TrameRadio trame;
    radio.read(&trame, sizeof(trame));

    bool estPremier = (trame.flags & 0x01) != 0;
    bool estDernier = (trame.flags & 0x02) != 0;

    // Nouveau message ou premier chunk
    if (estPremier || !enCours || trame.idMessage != idEnCours) {
      enCours = true;
      idEnCours = trame.idMessage;
      longueurTexte = 0;
      destination = &msgRecu;

      memset(destination, 0, sizeof(FullMessage));
      strncpy(destination->pseudo, trame.pseudo, sizeof(destination->pseudo) - 1);
      destination->priority = trame.priorite;
    }

    if (!destination) continue;

    // On ajoute le texte
    for (uint8_t i = 0; i < sizeof(trame.texte); ++i) {
      char c = trame.texte[i];
      if (c == '\0') break;
      if (longueurTexte < sizeof(destination->texte) - 1) {
        destination->texte[longueurTexte++] = c;
      }
    }
    destination->texte[longueurTexte] = '\0';

    // C'est le dernier chunk?
    if (estDernier) {
      enCours = false;
      destination = nullptr;
      messageComplet = true;
      break;
    }
  }

  return messageComplet;
}

#endif
