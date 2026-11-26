#include "macierz.h"
#include <stdlib.h>

struct Macierz {
    size_t wiersze;
    size_t kolumny;
    int *dane;
};

Macierz *Macierz_utworz(size_t wiersze, size_t kolumny) {
    if (wiersze == 0 || kolumny == 0) return NULL;

    Macierz *self = malloc(sizeof(Macierz));
    if (self == NULL) return NULL;

    self->dane = calloc(wiersze * kolumny, sizeof(int));
    if (self->dane == NULL) {
        free(self);
        return NULL;
    }

    self->wiersze = wiersze;
    self->kolumny = kolumny;
    return self;
}

void Macierz_zniszcz(Macierz *self) {
    if (self == NULL) return;
    free(self->dane);
    free(self);
}

int Macierz_pobierz(const Macierz *self, size_t wiersze, size_t kolumny) {
    return self->dane[wiersze * self->kolumny + kolumny];
}

void Macierz_ustaw(Macierz *self, size_t wiersze, size_t kolumny, int wartosc) {
    self->dane[wiersze * self->kolumny + kolumny] = wartosc;
}

size_t Macierz_wiersze(const Macierz *self) {
    return self->wiersze;
}

size_t Macierz_kolumny(const Macierz *self) {
    return self->kolumny;
}