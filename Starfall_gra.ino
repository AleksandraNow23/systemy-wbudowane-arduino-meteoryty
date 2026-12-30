#include <Adafruit_NeoPixel.h>


#define PIN_LED 6
#define SZEROKOSC 5
#define WYSOKOSC 8
#define LICZBA_DIOD 40
#define JASNOSC_BEZPIECZNA 20
#define LICZBA_METEOROW 3

Adafruit_NeoPixel strip(LICZBA_DIOD, PIN_LED, NEO_GRB + NEO_KHZ800);

// ==== mechanika====

struct Meteor {
    int x;
    int y;
    int kolor;                  // 0 = ognisty, 1 = lodowy cyjan, 2 = kosmiczny fiolet
    int dlugosc;                // długość ogona
    int predkosc;               // czas między krokami w ms (mniejsza wartość = szybciej)
    unsigned long ostatniRuch;
};

Meteor meteory[LICZBA_METEOROW];
int graczX = 2;
int punkty = 0;
bool graTrwa = false;

void rysujPiksel(int x, int y, int r, int g, int b);
void rysujMeteor(int x, int y, int typKoloru, int dlugosc = 3);
void rysujGracza(int x);
void animacjaStartu();
void animacjaGameOver(int wynik);

void narysujScianeGry() {
    strip.clear();
    for (int i = 0; i < LICZBA_METEOROW; i++) {
        rysujMeteor(meteory[i].x, meteory[i].y, meteory[i].kolor, meteory[i].dlugosc);
    }
    rysujGracza(graczX);
    strip.show();
}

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

    // Wraz ze wzrostem punktów gra przyspiesza, ale nie szybciej niż 60 ms
    int minPredkosc = 120 - punkty * 2;
    int maxPredkosc = 240 - punkty * 3;
    if (minPredkosc < 60) minPredkosc = 60;
    if (maxPredkosc < 100) maxPredkosc = 100;

    meteory[i].x = nowaKolumna;
    meteory[i].y = startY;
    meteory[i].kolor = random(0, 3);
    meteory[i].dlugosc = random(2, 5);
    meteory[i].predkosc = random(minPredkosc, maxPredkosc);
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
                punkty++;
                losujMeteor(i, 0);
            }
        }
    }

    return zmieniono;
}

void przesunGracza(int kierunek) {
    graczX += kierunek;
    if (graczX < 0) graczX = 0;
    if (graczX >= SZEROKOSC) graczX = SZEROKOSC - 1;
}

bool sprawdzKolizje() {
    for (int i = 0; i < LICZBA_METEOROW; i++) {
        if (meteory[i].x == graczX && meteory[i].y == WYSOKOSC - 1) {
            return true;
        }
    }
    return false;
}

void resetujGre() {
    graczX = 2;
    punkty = 0;
    inicjalizujMeteory();
    graTrwa = true;
}

// ==== animacja ====

void rysujPiksel(int x, int y, int r, int g, int b) {
    if (x < 0 || x >= SZEROKOSC || y < 0 || y >= WYSOKOSC) {
        return;
    }

    int numerDiody = 0;

    // Orientacja pionowa: gniazdo USB na dole
    numerDiody = x * WYSOKOSC + (7 - y);


    strip.setPixelColor(numerDiody, strip.Color(r, g, b));
}

void rysujMeteor(int x, int y, int typKoloru, int dlugosc) {
    if (dlugosc < 1) dlugosc = 1;

    int ogonR = 255, ogonG = 80, ogonB = 0;   // 0: ognisty
    if (typKoloru == 1) {                     // 1: lodowy cyjan
        ogonR = 0;
        ogonG = 200;
        ogonB = 255;
    }
    else if (typKoloru == 2) {              // 2: kosmiczny fiolet
        ogonR = 180;
        ogonG = 50;
        ogonB = 255;
    }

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
    }
    else {
        rysujPiksel(x, y, 255, 255, 255);
    }
}

void rysujGracza(int x) {
    // Dolny wiersz (y = 7), wyraźny zielony kolor odróżniający się od meteorytów
    rysujPiksel(x, WYSOKOSC - 1, 0, 255, 0);
}

void animacjaStartu() {
    for (int i = 0; i < 2; i++) {
        strip.clear();
        for (int x = 0; x < SZEROKOSC; x++) {
            rysujPiksel(x, WYSOKOSC - 1, 0, 255, 0);
        }
        strip.show();
        delay(150);

        strip.clear();
        strip.show();
        delay(120);
    }
}

void animacjaGameOver(int wynik) {
    // 3-krotne czerwone pulsowanie całej matrycy
    for (int i = 0; i < 3; i++) {
        for (int d = 0; d < LICZBA_DIOD; d++) {
            strip.setPixelColor(d, strip.Color(255, 0, 0));
        }
        strip.show();
        delay(220);

        strip.clear();
        strip.show();
        delay(180);
    }

    Serial.print("Wynik: ");
    Serial.println(wynik);
}

void obsluzSterowanie() {
    while (Serial.available() > 0) {
        char klawisz = Serial.read();

        // Ignorowanie znaków nowej linii z Serial Monitora
        if (klawisz == '\n' || klawisz == '\r') {
            continue;
        }

        // Po przegranej (graTrwa == false) przyjmujemy tylko klawisz restartu
        if (!graTrwa && klawisz != 'r' && klawisz != 'R') {
            continue;
        }

        if (klawisz == 'a' || klawisz == 'A') {
            przesunGracza(-1);
            if (graTrwa) {
                if (sprawdzKolizje()) {
                    graTrwa = false;
                    animacjaGameOver(punkty);
                }
                else {
                    narysujScianeGry();
                }
            }
        }
        else if (klawisz == 'd' || klawisz == 'D') {
            przesunGracza(1);
            if (graTrwa) {
                if (sprawdzKolizje()) {
                    graTrwa = false;
                    animacjaGameOver(punkty);
                }
                else {
                    narysujScianeGry();
                }
            }
        }
        else if (klawisz == 'r' || klawisz == 'R') {
            resetujGre();
            animacjaStartu();
            narysujScianeGry();
        }
    }
}

void setup() {
    Serial.begin(9600);
    strip.begin();
    strip.setBrightness(JASNOSC_BEZPIECZNA);
    strip.clear();
    strip.show();

    randomSeed(analogRead(A0));
    resetujGre();
    animacjaStartu();
    narysujScianeGry();
}

void loop() {
    obsluzSterowanie();

    if (graTrwa && aktualizujMeteory()) {
        if (sprawdzKolizje()) {
            graTrwa = false;
            animacjaGameOver(punkty);
            return;
        }

        narysujScianeGry();
    }
}
