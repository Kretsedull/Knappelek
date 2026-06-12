#include <Wire.h>
#include <Adafruit_NeoTrellis.h>

const int X_DIM = 8;
const int Y_DIM = 8;

// Lager ettt objekt per brett med riktig I2C-adresse. (2 x 2 brett)
Adafruit_NeoTrellis t_array[2][2] = {
  { Adafruit_NeoTrellis(0x2E), Adafruit_NeoTrellis(0x2F) },
  { Adafruit_NeoTrellis(0x30), Adafruit_NeoTrellis(0x31) }
};

// Samler de fire brettene i ett multitrellis-objekt.
Adafruit_MultiTrellis trellis((Adafruit_NeoTrellis *)t_array, 2, 2);

// Fargepalett
uint32_t farger[] = {
  seesaw_NeoPixel::Color(0, 0, 0),      // av
  seesaw_NeoPixel::Color(255, 0, 0),    // rød
  seesaw_NeoPixel::Color(255, 85, 0),   // oransje
  seesaw_NeoPixel::Color(255, 200, 0),  // gul
  seesaw_NeoPixel::Color(0, 230, 0),    // grønn
  seesaw_NeoPixel::Color(0, 0, 255),    // blå
  seesaw_NeoPixel::Color(65, 0, 180),   // indigo
  seesaw_NeoPixel::Color(140, 0, 160),  // fiolett
  seesaw_NeoPixel::Color(230, 255, 200) // hvit
};

const int LYS_AV = 0;
const int ANTALL_FARGER = sizeof(farger) / sizeof(farger[0]);

// til å lagre tidspunkt hver knapp blir trykket,  
// brukes for å sjekke hvor lang tid det tar før knapp slippes igjen
unsigned long pressTime[X_DIM][Y_DIM] = {0};

// til å lagre gjeldende farge per knapp
int knappFarge[X_DIM][Y_DIM];

TrellisCallback keyCallback(keyEvent evt);

// Oppstartsfarger fra basic-eksempelet
uint32_t Wheel(byte WheelPos) {
  if (WheelPos < 85) {
    return seesaw_NeoPixel::Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  } else if (WheelPos < 170) {
    WheelPos -= 85;
    return seesaw_NeoPixel::Color(255 - WheelPos * 3, 0, WheelPos * 3);
  } else {
    WheelPos -= 170;
    return seesaw_NeoPixel::Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
}

// oppstarts-koden
void setup() {

  if (!trellis.begin()) {
    while (1); // Frys programmet hvis initialisering feiler.
  }

  // Oppstartssekvens (regnbuefarger)
  for (int i = 0; i < X_DIM * Y_DIM; i++) {
    trellis.setPixelColor(i, Wheel(map(i, 0, X_DIM * Y_DIM, 0, 255)));
    trellis.show();
    delay(50);
  }

  // Lysstyrke for alle fire brett
  for (int row = 0; row < 2; row++) {
    for (int col = 0; col < 2; col++) {
      t_array[row][col].pixels.setBrightness(50);
    }
  }

  // Slukk alle og lagre alle knappenes farge som LYS_AV.
  for (int y = 0; y < Y_DIM; y++) {
    for (int x = 0; x < X_DIM; x++) {
      trellis.setPixelColor(x, y, farger[LYS_AV]);
      knappFarge[x][y] = LYS_AV;
    }
  }
  trellis.show(); // vis oppdatert brett

  // Registrer callback for alle knapper
  for (int y = 0; y < Y_DIM; y++) {
    for (int x = 0; x < X_DIM; x++) {
      trellis.activateKey(x, y, SEESAW_KEYPAD_EDGE_RISING, true);
      trellis.activateKey(x, y, SEESAW_KEYPAD_EDGE_FALLING, true);
      trellis.registerCallback(x, y, keyCallback);
    }
  }
}

TrellisCallback keyCallback(keyEvent evt) {
  int x = evt.bit.NUM % X_DIM;
  int y = evt.bit.NUM / X_DIM;

  // sjekker om knapp har blitt trykket.
  if (evt.bit.EDGE == SEESAW_KEYPAD_EDGE_RISING) {
    pressTime[x][y] = millis(); // lagrer tidspunkt knapp ble trykket.

    int nyIndeks;

    // sjekker om knapp allerede er skrudd av (siste indeks i farge-array)
    if (knappFarge[x][y] == ANTALL_FARGER - 1) { 
      nyIndeks = 0; // settes til første indeks igjen
    } else {
      nyIndeks = knappFarge[x][y] + 1; // ellers økes indeks med +1.
    }

    knappFarge[x][y] = nyIndeks; // lagrer ny indeks for gjeldende knapp
    trellis.setPixelColor(x, y, farger[nyIndeks]); // ny farge settes for gjeldende knapp

  // sjekker om knappen har blitt sluppet
  } else if (evt.bit.EDGE == SEESAW_KEYPAD_EDGE_FALLING) { 

    // langt trykk: slukk hvis knappen ble holdt inne i minst 500 ms
    if (millis() - pressTime[x][y] >= 500) {
      knappFarge[x][y] = LYS_AV;
      trellis.setPixelColor(x, y, farger[LYS_AV]);
    }
  }

  trellis.show();
  return 0;
}

void loop() {
  trellis.read();
  delay(20);
}