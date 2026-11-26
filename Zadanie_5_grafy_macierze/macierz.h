#ifndef MACIERZ_H
#define MACIERZ_H

#include <stddef.h>

typedef struct Macierz Macierz;

Macierz *Macierz_utworz(size_t wiersze, size_t kolumny);
void Macierz_zniszcz(Macierz *self);

int Macierz_pobierz(const Macierz *self, size_t wiersze, size_t kolumny);
void Macierz_ustaw(Macierz *self, size_t wiersze, size_t kolumny, int wartosc);
size_t Macierz_wiersze(const Macierz *self);
size_t Macierz_kolumny(const Macierz *self);

#endif