#ifndef GRAF_H
#define GRAF_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    GRAF_NIESKIEROWANY,
    GRAF_SKIEROWANY
} TypGrafu;

typedef struct Graf Graf;
typedef struct WezelListy WezelListy;

// Konstruktor / Destruktor
Graf *Graf_utworz(const char *tytul, TypGrafu typ);
void Graf_zniszcz(Graf *self);

// Modyfikacja stanu
bool Graf_ustawTytul(Graf *self, const char *tytul);
void Graf_ustawTyp(Graf *self, TypGrafu typ);
int Graf_dodajWierzcholek(Graf *self, const char *etykieta);
bool Graf_dodajKrawedz(Graf *self, const char *etykietaU, const char *etykietaV, const char *etykietaKrawedzi);
bool Graf_przebudujReprezentacje(Graf *self);

// Zapytania i gettery
const char *Graf_tytul(const Graf *self);
TypGrafu Graf_typ(const Graf *self);
size_t Graf_liczbaWierzcholkow(const Graf *self);
size_t Graf_liczbaKrawedzi(const Graf *self);
const char *Graf_etykietaWierzcholka(const Graf *self, size_t indeks);
const char *Graf_etykietaKrawedzi(const Graf *self, size_t indeks);
int Graf_znajdzIndeksWierzcholka(const Graf *self, const char *etykieta);

bool Graf_czyIstniejeKrawedz(const Graf *self, const char *etykietaU, const char *etykietaV);
size_t Graf_stopienWierzcholka(const Graf *self, const char *etykieta);

int Graf_wartoscSasiedztwa(const Graf *self, size_t u, size_t v);
int Graf_wartoscIncydencji(const Graf *self, size_t w, size_t e);
bool Graf_maMacierzSasiedztwa(const Graf *self);
bool Graf_maMacierzIncydencji(const Graf *self);

// Iteracja po liście incydencji wierzchołka
const WezelListy *Graf_pierwszyIncydentny(const Graf *self, size_t indeksWierzcholka);
const WezelListy *WezelListy_nastepny(const WezelListy *wezel);
size_t WezelListy_indeksCelu(const WezelListy *wezel);
size_t WezelListy_indeksKrawedzi(const WezelListy *wezel);

#endif