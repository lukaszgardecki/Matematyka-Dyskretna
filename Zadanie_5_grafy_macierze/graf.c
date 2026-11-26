#include "graf.h"
#include "macierz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct WezelListy {
    size_t indeksCel;
    size_t indeksKrawedzi;
    WezelListy *nastepny;
};

typedef struct {
    size_t u;
    size_t v;
    char *etykieta;
    double waga;
} Krawedz;

struct Graf {
    char *tytul;
    TypGrafu typ;

    size_t n;
    size_t m;
    size_t pojemnoscWierzcholkow;
    size_t pojemnoscKrawedzi;

    char **etykietyWierzcholkow;
    Krawedz *krawedzie;

    Macierz *macierzSasiedztwa;
    Macierz *macierzIncydencji;
    WezelListy **listaIncydencji;
};

// --- Prywatne metody pomocnicze ---

static char *kopiujNapis(const char *zrodlo) {
    if (zrodlo == NULL) return NULL;
    size_t dlugosc = strlen(zrodlo) + 1;
    char *kopia = malloc(dlugosc);
    if (kopia != NULL) {
        memcpy(kopia, zrodlo, dlugosc);
    }
    return kopia;
}

static void zwolnijListeIncydencji(WezelListy **lista, size_t n) {
    if (lista == NULL) return;
    for (size_t i = 0; i < n; i++) {
        WezelListy *obecny = lista[i];
        while (obecny != NULL) {
            WezelListy *nastepny = obecny->nastepny;
            free(obecny);
            obecny = nastepny;
        }
    }
    free(lista);
}

static void zwolnijReprezentacje(Graf *self) {
    Macierz_zniszcz(self->macierzSasiedztwa);
    self->macierzSasiedztwa = NULL;

    Macierz_zniszcz(self->macierzIncydencji);
    self->macierzIncydencji = NULL;

    zwolnijListeIncydencji(self->listaIncydencji, self->n);
    self->listaIncydencji = NULL;
}

static bool dopiszDoListyIncydencji(WezelListy **glowa, size_t indeksCel, size_t indeksKrawedzi) {
    WezelListy *nowy = malloc(sizeof(WezelListy));
    if (nowy == NULL) return false;
    nowy->indeksCel = indeksCel;
    nowy->indeksKrawedzi = indeksKrawedzi;
    nowy->nastepny = NULL;

    if (*glowa == NULL) {
        *glowa = nowy;
    } else {
        WezelListy *obecny = *glowa;
        while (obecny->nastepny != NULL) {
            obecny = obecny->nastepny;
        }
        obecny->nastepny = nowy;
    }
    return true;
}

Graf *Graf_utworz(const char *tytul, TypGrafu typ) {
    Graf *self = calloc(1, sizeof(Graf));
    if (self == NULL) return NULL;

    self->tytul = kopiujNapis(tytul != NULL ? tytul : "Bez nazwy");
    if (self->tytul == NULL) {
        free(self);
        return NULL;
    }
    self->typ = typ;
    return self;
}

void Graf_zniszcz(Graf *self) {
    if (self == NULL) return;
    zwolnijReprezentacje(self);

    if (self->etykietyWierzcholkow != NULL) {
        for (size_t i = 0; i < self->n; i++) {
            free(self->etykietyWierzcholkow[i]);
        }
        free(self->etykietyWierzcholkow);
    }

    if (self->krawedzie != NULL) {
        for (size_t i = 0; i < self->m; i++) {
            free(self->krawedzie[i].etykieta);
        }
        free(self->krawedzie);
    }

    free(self->tytul);
    free(self);
}

bool Graf_ustawTytul(Graf *self, const char *tytul) {
    if (self == NULL || tytul == NULL) return false;
    char *kopia = kopiujNapis(tytul);
    if (kopia == NULL) return false;
    free(self->tytul);
    self->tytul = kopia;
    return true;
}

void Graf_ustawTyp(Graf *self, TypGrafu typ) {
    if (self != NULL) {
        self->typ = typ;
    }
}

int Graf_znajdzIndeksWierzcholka(const Graf *self, const char *etykieta) {
    if (self == NULL || etykieta == NULL || self->etykietyWierzcholkow == NULL) return -1;
    for (size_t i = 0; i < self->n; i++) {
        if (strcmp(self->etykietyWierzcholkow[i], etykieta) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int Graf_dodajWierzcholek(Graf *self, const char *etykieta) {
    if (self == NULL || etykieta == NULL) return -1;
    int istniejacy = Graf_znajdzIndeksWierzcholka(self, etykieta);
    if (istniejacy != -1) return istniejacy;

    char *kopia = kopiujNapis(etykieta);
    if (kopia == NULL) return -1;

    if (self->etykietyWierzcholkow == NULL || self->n >= self->pojemnoscWierzcholkow) {
        size_t nowaPojemnosc = (self->pojemnoscWierzcholkow == 0) ? 8 : self->pojemnoscWierzcholkow * 2;
        char **nowaTablica = realloc(self->etykietyWierzcholkow, nowaPojemnosc * sizeof(char *));
        if (nowaTablica == NULL) {
            free(kopia);
            return -1;
        }
        self->etykietyWierzcholkow = nowaTablica;
        self->pojemnoscWierzcholkow = nowaPojemnosc;
    }

    self->etykietyWierzcholkow[self->n] = kopia;
    return (int)(self->n++);
}

bool Graf_dodajKrawedz(Graf *self, const char *etykietaU, const char *etykietaV, const char *etykietaKrawedzi) {
    if (self == NULL || etykietaU == NULL || etykietaV == NULL) return false;
    int u = Graf_znajdzIndeksWierzcholka(self, etykietaU);
    int v = Graf_znajdzIndeksWierzcholka(self, etykietaV);
    if (u == -1 || v == -1) return false;

    char *kopiaEtykiety = NULL;
    if (etykietaKrawedzi != NULL && etykietaKrawedzi[0] != '\0') {
        kopiaEtykiety = kopiujNapis(etykietaKrawedzi);
    } else {
        char domyslna[32];
        snprintf(domyslna, sizeof(domyslna), "e%zu", self->m + 1);
        kopiaEtykiety = kopiujNapis(domyslna);
    }
    if (kopiaEtykiety == NULL) return false;

    if (self->krawedzie == NULL || self->m >= self->pojemnoscKrawedzi) {
        size_t nowaPojemnosc = (self->pojemnoscKrawedzi == 0) ? 8 : self->pojemnoscKrawedzi * 2;
        Krawedz *nowaTablica = realloc(self->krawedzie, nowaPojemnosc * sizeof(Krawedz));
        if (nowaTablica == NULL) {
            free(kopiaEtykiety);
            return false;
        }
        self->krawedzie = nowaTablica;
        self->pojemnoscKrawedzi = nowaPojemnosc;
    }

    self->krawedzie[self->m].u = (size_t)u;
    self->krawedzie[self->m].v = (size_t)v;
    self->krawedzie[self->m].waga = 1.0;
    self->krawedzie[self->m].etykieta = kopiaEtykiety;
    self->m++;
    return true;
}

bool Graf_przebudujReprezentacje(Graf *self) {
    if (self == NULL) return false;
    zwolnijReprezentacje(self);

    if (self->n == 0) return true;

    Macierz *nowaSasiedztwa = Macierz_utworz(self->n, self->n);
    if (nowaSasiedztwa == NULL) {
        return false;
    }

    Macierz *nowaIncydencji = NULL;
    if (self->m > 0) {
        nowaIncydencji = Macierz_utworz(self->n, self->m);
        if (nowaIncydencji == NULL) {
            Macierz_zniszcz(nowaSasiedztwa);
            return false;
        }
    }

    WezelListy **nowaLista = calloc(self->n, sizeof(WezelListy *));
    if (nowaLista == NULL) {
        Macierz_zniszcz(nowaIncydencji);
        Macierz_zniszcz(nowaSasiedztwa);
        return false;
    }

    self->macierzSasiedztwa = nowaSasiedztwa;
    self->macierzIncydencji = nowaIncydencji;
    self->listaIncydencji = nowaLista;

    for (size_t e = 0; e < self->m; e++) {
        size_t u = self->krawedzie[e].u;
        size_t v = self->krawedzie[e].v;

        // 1. Macierz sąsiedztwa
        Macierz_ustaw(self->macierzSasiedztwa, u, v, 1);
        if (self->typ == GRAF_NIESKIEROWANY) {
            Macierz_ustaw(self->macierzSasiedztwa, v, u, 1);
        }

        // 2. Macierz incydencji
        if (self->macierzIncydencji != NULL) {
            if (self->typ == GRAF_NIESKIEROWANY) {
                Macierz_ustaw(self->macierzIncydencji, u, e, 1);
                Macierz_ustaw(self->macierzIncydencji, v, e, 1);
            } else {
                if (u == v) {
                    Macierz_ustaw(self->macierzIncydencji, u, e, 2);
                } else {
                    Macierz_ustaw(self->macierzIncydencji, u, e, -1);
                    Macierz_ustaw(self->macierzIncydencji, v, e, 1);
                }
            }
        }

        // 3. Lista incydencji
        if (!dopiszDoListyIncydencji(&self->listaIncydencji[u], v, e)) {
            zwolnijReprezentacje(self);
            return false;
        }
        if (self->typ == GRAF_NIESKIEROWANY && u != v) {
            if (!dopiszDoListyIncydencji(&self->listaIncydencji[v], u, e)) {
                zwolnijReprezentacje(self);
                return false;
            }
        }
    }
    return true;
}


const char *Graf_tytul(const Graf *self) {
    return (self != NULL) ? self->tytul : "";
}

TypGrafu Graf_typ(const Graf *self) {
    return (self != NULL) ? self->typ : GRAF_NIESKIEROWANY;
}

size_t Graf_liczbaWierzcholkow(const Graf *self) {
    return (self != NULL) ? self->n : 0;
}

size_t Graf_liczbaKrawedzi(const Graf *self) {
    return (self != NULL) ? self->m : 0;
}

const char *Graf_etykietaWierzcholka(const Graf *self, size_t indeks) {
    if (self == NULL || self->etykietyWierzcholkow == NULL || indeks >= self->n) return "";
    return self->etykietyWierzcholkow[indeks];
}

const char *Graf_etykietaKrawedzi(const Graf *self, size_t indeks) {
    if (self == NULL || self->krawedzie == NULL || indeks >= self->m) return "";
    return self->krawedzie[indeks].etykieta;
}

bool Graf_czyIstniejeKrawedz(const Graf *self, const char *etykietaU, const char *etykietaV) {
    if (self == NULL || self->macierzSasiedztwa == NULL) return false;
    int u = Graf_znajdzIndeksWierzcholka(self, etykietaU);
    int v = Graf_znajdzIndeksWierzcholka(self, etykietaV);
    if (u == -1 || v == -1) return false;
    return Macierz_pobierz(self->macierzSasiedztwa, (size_t)u, (size_t)v) != 0;
}

size_t Graf_stopienWierzcholka(const Graf *self, const char *etykieta) {
    if (self == NULL || self->listaIncydencji == NULL) return 0;
    int idx = Graf_znajdzIndeksWierzcholka(self, etykieta);
    if (idx == -1) return 0;

    size_t stopien = 0;
    const WezelListy *obecny = self->listaIncydencji[idx];
    while (obecny != NULL) {
        stopien++;
        obecny = obecny->nastepny;
    }
    return stopien;
}

int Graf_wartoscSasiedztwa(const Graf *self, size_t u, size_t v) {
    if (self == NULL || self->macierzSasiedztwa == NULL) return 0;
    return Macierz_pobierz(self->macierzSasiedztwa, u, v);
}

int Graf_wartoscIncydencji(const Graf *self, size_t w, size_t e) {
    if (self == NULL || self->macierzIncydencji == NULL) return 0;
    return Macierz_pobierz(self->macierzIncydencji, w, e);
}

bool Graf_maMacierzSasiedztwa(const Graf *self) {
    return (self != NULL && self->macierzSasiedztwa != NULL);
}

bool Graf_maMacierzIncydencji(const Graf *self) {
    return (self != NULL && self->macierzIncydencji != NULL);
}

const WezelListy *Graf_pierwszyIncydentny(const Graf *self, size_t indeksWierzcholka) {
    if (self == NULL || self->listaIncydencji == NULL || indeksWierzcholka >= self->n) return NULL;
    return self->listaIncydencji[indeksWierzcholka];
}

const WezelListy *WezelListy_nastepny(const WezelListy *wezel) {
    return (wezel != NULL) ? wezel->nastepny : NULL;
}

size_t WezelListy_indeksCelu(const WezelListy *wezel) {
    return (wezel != NULL) ? wezel->indeksCel : 0;
}

size_t WezelListy_indeksKrawedzi(const WezelListy *wezel) {
    return (wezel != NULL) ? wezel->indeksKrawedzi : 0;
}