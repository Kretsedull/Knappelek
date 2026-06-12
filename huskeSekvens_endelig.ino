#include <Wire.h>
#include <Adafruit_NeoTrellis.h>

// Lag ett objekt per brett med riktig I2C-adresse
Adafruit_NeoTrellis t_array[2][2] = {
  { Adafruit_NeoTrellis(0x2E), Adafruit_NeoTrellis(0x2F) },
  { Adafruit_NeoTrellis(0x30), Adafruit_NeoTrellis(0x31) }
};

// Samle de fire brettene i ett multitrellis-objekt
Adafruit_MultiTrellis trellis((Adafruit_NeoTrellis *)t_array, 2, 2);

// Fargepalett
uint32_t farger[] = {
  seesaw_NeoPixel::Color(40, 0, 0),       // Indeks 0 = rød
  seesaw_NeoPixel::Color(0, 40, 0),       // Indeks 1 = grønn
  seesaw_NeoPixel::Color(0, 0, 40),       // Indeks 2 = blå
  seesaw_NeoPixel::Color(255, 255, 0),    // Indeks 3 = gul
  seesaw_NeoPixel::Color(0, 255, 255),    // Indeks 4 = turkis
  seesaw_NeoPixel::Color(40, 40, 40),     // Indeks 5 = hvitt lys
  seesaw_NeoPixel::Color(0, 0, 0)         // Indeks 6 = lys av
};

// Farger sekvensen kan vises i (ikke grønn/rød – de betyr rett/feil)
int visFarger[] = {2, 3, 4, 5};   // blå, gul, turkis, hvit
int antallVisFarger = 4;

// for å lagre tidspunkt hver knapp blir trykket, 
// brukes for å sjekke hvor lang tid det tar før knapp slippes
unsigned long pressTime[8][8] = {0};

// for å lagre gjeldende farge per knapp
int knappFarge[8][8];

// Spilltilstand, starter med å vise sekvens
enum Tilstand { T_VIS, T_INPUT, T_SUKSESS, T_FEIL, T_SEIER };
Tilstand tilstand = T_VIS;

int runde = 1;            // 1..10
int SekvensLengde = 1;    // lik runde
bool iSekvens[64];        // hvilke knapper hører til mønsteret
bool truffet[64];         // hvilke riktige knapper er trykket
int antallTrykket = 0;

TrellisCallback keyCallback(keyEvent evt);


// Hjelpefunksjoner 
void slukkAlle() {
  for (int i = 0; i < 64; i++) trellis.setPixelColor(i, farger[6]);
  trellis.show(); // viser oppdatert brett
}

void fyllAlle(uint32_t c) {
  for (int i = 0; i < 64; i++) trellis.setPixelColor(i, c);
  trellis.show();
}

void fyllSekvens(uint32_t c) {
  for (int i = 0; i < 64; i++) {
    if (iSekvens[i]) trellis.setPixelColor(i, c);
    else trellis.setPixelColor(i, farger[6]);
  }
  trellis.show();
}

void lagSekvens(int antall) {
  for (int i = 0; i < 64; i++) iSekvens[i] = false;
  int plassert = 0;
  while (plassert < antall) {
    int k = random(64);          // 0..63
    if (!iSekvens[k]) { iSekvens[k] = true; plassert++; }
  }
}

void visSekvens() {
  uint32_t farge = farger[ visFarger[(runde - 1) % antallVisFarger] ];
  for (int i = 0; i < 64; i++) {
    if (iSekvens[i]) {
      trellis.setPixelColor(i, farge); // sekvensknappene vises i rundens farge
    } else {
      trellis.setPixelColor(i, farger[6]); // av
    }
  }
  trellis.show(); 
  delay(1000);   // lyser i ett sekund
  slukkAlle();
}


// Oppstartskode
void setup() {

  if (!trellis.begin()) {
    while (1);  // Frys programmet hvis initialisering feiler.
  }

  // leser den analoge spenningen på pinne A0 og gir et tall mellom 0 og 1023.
  // A0 må være ledig.
  randomSeed(analogRead(A0));   
  tilstand = T_VIS;
  runde = 1;
  SekvensLengde = 1;

  for (int y = 0; y < 8; y++){
    for (int x = 0; x < 8; x++){
      knappFarge[x][y] = 6;  // 6 = lys av, som standard
    }
  }

  // Registrer callback for alle 64 knapper
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      trellis.activateKey(x, y, SEESAW_KEYPAD_EDGE_RISING, true);   // knapp trykket ned
      trellis.activateKey(x, y, SEESAW_KEYPAD_EDGE_FALLING, true);  // knapp sluppet
      trellis.registerCallback(x, y, keyCallback);
    }
  }

  // Tenn alle piksler som blå ved oppstart, for å indikere at brettet er på
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {
      trellis.setPixelColor(x, y, farger[2]);
    }
  }
  trellis.show();
  delay(2000);

  // Slukk alle knappene igjen
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 8; x++)
      trellis.setPixelColor(x, y, farger[6]);
  trellis.show();
}


// keyCallback-metoden som kalles hver gang en tast registrerer en hendelse (keyEvent)
// kjøres inne i trellis.read()
TrellisCallback keyCallback(keyEvent evt) {
  // Reager bare i input-fasen, og bare når en knapp trykkes ned.
  if (tilstand != T_INPUT) return 0;
  if (evt.bit.EDGE != SEESAW_KEYPAD_EDGE_RISING) return 0;

  int key = evt.bit.NUM;         // global indeks 0–63 i multitrellis

  if (iSekvens[key]) {
    if (!truffet[key]) {         // riktig, og ikke trykket før
      truffet[key] = true;
      antallTrykket++;
      trellis.setPixelColor(key, farger[1]); // grønn = riktig
      trellis.show();
      if (antallTrykket == SekvensLengde)
        tilstand = T_SUKSESS;     // hele sekvensen truffet
    }
  } else {
    tilstand = T_FEIL;           // feil knapp
  }
  return 0;
}


// Styrer tilstandene og timing i programmet
void loop() {
  switch (tilstand) {

    case T_VIS:
      lagSekvens(SekvensLengde);
      visSekvens();                              // lyser 1 sek, så slukk
      for (int i = 0; i < 64; i++) truffet[i] = false;
      antallTrykket = 0;
      trellis.read();                            // tøm trykk gjort under visning
      tilstand = T_INPUT;
      break;

    case T_INPUT:
      trellis.read();                            // callbacken håndterer trykk
      break;

    case T_SUKSESS:
      fyllSekvens(farger[1]);  delay(2000);      // kun sekvensknappene grønt i 2 sek
      slukkAlle();             delay(1000);      // av i 1 sek
      runde++;
      if (runde > 10) {
        tilstand = T_SEIER;
      } else {
        SekvensLengde = runde;
        tilstand = T_VIS;
      }
      break;

    case T_FEIL:
      fyllAlle(farger[0]);  delay(2000);         // rødt
      slukkAlle();          delay(1000);
      runde = 1; SekvensLengde = 1;              // start på nytt
      tilstand = T_VIS;
      break;

    case T_SEIER:
      for (int i = 0; i < 5; i++) {              // feiringsblink
        fyllAlle(farger[1]); delay(300);
        slukkAlle();         delay(300);
      }
      runde = 1; SekvensLengde = 1;
      tilstand = T_VIS;
      break;
  }

  delay(20);
}