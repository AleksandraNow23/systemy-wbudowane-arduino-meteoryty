#include <Adafruit_NeoPixel.h>

#define PIN_LED 6
#define SZEROKOSC 5
#define WYSOKOSC 8
#define LICZBA_DIOD 40
#define JASNOSC_BEZPIECZNA 20
#define LICZBA_METEOROW 3

Adafruit_NeoPixel strip(LICZBA_DIOD, PIN_LED, NEO_GRB + NEO_KHZ800);

// ==== Mechanika  ====

struct Meteor {
  int x;
  int y;
  int kolor;     // 0 = ognisty, 1 = lodowy cyjan, 2 = kosmiczny fiolet
  int dlugosc;   // długość ogona
  int predkosc;  // czas między krokami w ms (mniejsza wartość = szybciej)
  unsigned long ostatniRuch;
};

Meteor meteory[LICZBA_METEOROW];

void losujMeteor(int i, int startY) {
  int nowaKolumna;
  bool zajeta;

  // Pilnujemy, żeby dwa meteoryty nie leciały w tej samej kolumnie
  do {
    nowaKolumna = random(0, SZEROKOSC);
    zajeta = false;
    for (int j = 0; j < LICZBA_METEOROW; j++) {
      if (j != i && meteory[j].x == nowaKolumna) {
        zajeta = true;
        break;
      }
    }
  } while (zajeta);

  meteory[i].x = nowaKolumna;
  meteory[i].y = startY;
  meteory[i].kolor = random(0, 3);
  meteory[i].dlugosc = random(2, 5);
  meteory[i].predkosc = random(90, 220);
  meteory[i].ostatniRuch = millis();
}

void inicjalizujMeteory() {
  for (int i = 0; i < LICZBA_METEOROW; i++) {
    meteory[i].x = -1;
  }

  // Start na ujemnych y (0, -3, -6), żeby meteoryty wlatywały po kolei
  for (int i = 0; i < LICZBA_METEOROW; i++) {
    losujMeteor(i, -i * 3);
  }
}

bool aktualizujMeteory() {
  unsigned long teraz = millis();
  bool zmieniono = false;

  for (int i = 0; i < LICZBA_METEOROW; i++) {
    if (teraz - meteory[i].ostatniRuch >= (unsigned long)meteory[i].predkosc) {
      meteory[i].ostatniRuch = teraz;
      meteory[i].y++;
      zmieniono = true;

      if (meteory[i].y - meteory[i].dlugosc >= WYSOKOSC) {
        losujMeteor(i, 0);
      }
    }
  }

  return zmieniono;
}

// ==== Animacja ====

void rysujPiksel(int x, int y, int r, int g, int b) {
  if (x < 0 || x >= SZEROKOSC || y < 0 || y >= WYSOKOSC) {
    return;
  }

  int numerDiody = 0;

  // Orientacja pionowa: gniazdo USB na dole
  numerDiody = x * WYSOKOSC + (7 - y);


  strip.setPixelColor(numerDiody, strip.Color(r, g, b));
}

void rysujMeteor(int x, int y, int typKoloru, int dlugosc = 3) {
  if (dlugosc < 1) dlugosc = 1;

  int ogonR = 255, ogonG = 80, ogonB = 0;   // 0: ognisty
  if (typKoloru == 1) {                     // 1: lodowy cyjan
    ogonR = 0;
    ogonG = 200;
    ogonB = 255;
  } else if (typKoloru == 2) {              // 2: kosmiczny fiolet
    ogonR = 180;
    ogonG = 50;
    ogonB = 255;
  }

  // Ogon nad głową meteorytu (coraz ciemniejszy wyżej)
  for (int i = 1; i <= dlugosc; i++) {
    int yOgona = y - i;
    int skala = dlugosc - i + 1;
    rysujPiksel(x, yOgona,
                (ogonR * skala) / (dlugosc + 1),
                (ogonG * skala) / (dlugosc + 1),
                (ogonB * skala) / (dlugosc + 1));
  }

  // Jasna głowa meteorytu (na dolnej krawędzi delikatna zmiana odcienia jednej diody)
  if (y == WYSOKOSC - 1) {
    rysujPiksel(x, y, 255, 220, 120);
  } else {
    rysujPiksel(x, y, 255, 255, 255);
  }
}

void narysujKlatke() {
  strip.clear();
  for (int i = 0; i < LICZBA_METEOROW; i++) {
    rysujMeteor(meteory[i].x, meteory[i].y, meteory[i].kolor, meteory[i].dlugosc);
  }
  strip.show();
}

void setup() {
  strip.begin();
  strip.setBrightness(JASNOSC_BEZPIECZNA);
  strip.clear();
  strip.show();
  randomSeed(analogRead(A0));
  inicjalizujMeteory();
  narysujKlatke();
}

void loop() {
  // Odświeżamy matrycę tylko wtedy, gdy przynajmniej jeden meteor się ruszył
  if (aktualizujMeteory()) {
    narysujKlatke();
  }
}
