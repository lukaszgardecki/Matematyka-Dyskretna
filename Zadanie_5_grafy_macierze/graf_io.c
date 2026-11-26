#include "graf_io.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static bool czyRowne(const char *a, const char *b) {
    return strcmp(a, b) == 0;
}

static bool czyZaczynaSieOd(const char *tekst, const char *prefiks) {
    return strncmp(tekst, prefiks, strlen(prefiks)) == 0;
}

static bool czyZawieraZnak(const char *tekst, char znak) {
    return strchr(tekst, znak) != NULL;
}

static void przytnijBialeZnaki(char *tekst) {
    if (tekst == NULL) return;
    char *start = tekst;
    while (isspace((unsigned char)*start)) start++;
    if (start != tekst) {
        memmove(tekst, start, strlen(start) + 1);
    }
    size_t len = strlen(tekst);
    while (len > 0 && isspace((unsigned char)tekst[len - 1])) {
        tekst[--len] = '\0';
    }
}

static char *wczytajDynamicznaLinie(FILE *strumien) {
    size_t pojemnosc = 128;
    size_t dlugosc = 0;
    char *bufor = malloc(pojemnosc);
    if (bufor == NULL) return NULL;

    int znak;
    while ((znak = fgetc(strumien)) != EOF) {
        if (znak == '\r') continue;
        if (znak == '\n') break;

        if (dlugosc + 1 >= pojemnosc) {
            pojemnosc *= 2;
            char *nowyBufor = realloc(bufor, pojemnosc);
            if (nowyBufor == NULL) {
                free(bufor);
                return NULL;
            }
            bufor = nowyBufor;
        }
        bufor[dlugosc++] = (char)znak;
    }

    if (znak == EOF && dlugosc == 0) {
        free(bufor);
        return NULL;
    }

    bufor[dlugosc] = '\0';
    return bufor;
}

static char *pobierzNastepnaPoprawnaLinie(FILE *strumien) {
    char *linia = NULL;
    while ((linia = wczytajDynamicznaLinie(strumien)) != NULL) {
        if (czyZaczynaSieOd(linia, "#")) {
            free(linia);
            continue;
        }
        przytnijBialeZnaki(linia);
        if (linia[0] == '\0') {
            free(linia);
            continue;
        }
        return linia;
    }
    return NULL;
}

static void zwolnijTabliceNapisow(char **tablica, size_t liczba) {
    if (tablica == NULL) return;
    for (size_t i = 0; i < liczba; i++) {
        free(tablica[i]);
    }
    free(tablica);
}

Graf *GrafIO_wczytajZeStrumienia(FILE *wejscie) {
    if (wejscie == NULL) return NULL;

    Graf *graf = Graf_utworz("Bez nazwy", GRAF_NIESKIEROWANY);
    if (graf == NULL) return NULL;

    char *linia = NULL;
    size_t zadeklarowaneWierzcholki = 0;

    // 1. Nagłówki
    while ((linia = pobierzNastepnaPoprawnaLinie(wejscie)) != NULL) {
        if (czyZaczynaSieOd(linia, "TITLE=")) {
            Graf_ustawTytul(graf, linia + strlen("TITLE="));
            free(linia);
        } else if (czyZaczynaSieOd(linia, "GRAPHTYPE=")) {
            if (czyRowne(linia + strlen("GRAPHTYPE="), "DIRECTED")) {
                Graf_ustawTyp(graf, GRAF_SKIEROWANY);
            } else {
                Graf_ustawTyp(graf, GRAF_NIESKIEROWANY);
            }
            free(linia);
        } else if (isdigit((unsigned char)linia[0]) && !czyZawieraZnak(linia, '=')) {
            zadeklarowaneWierzcholki = (size_t)strtoull(linia, NULL, 10);
            free(linia);
            break;
        } else {
            free(linia);
        }
    }

    // 2. Etykiety wierzchołków
    for (size_t i = 0; i < zadeklarowaneWierzcholki; i++) {
        linia = pobierzNastepnaPoprawnaLinie(wejscie);
        if (linia == NULL) break;
        if (Graf_dodajWierzcholek(graf, linia) == -1) {
            free(linia);
            Graf_zniszcz(graf);
            return NULL;
        }
        free(linia);
    }

    // 3. Deklaracje etykiet krawędzi
    char **etykietyKrawedzi = NULL;
    size_t liczbaEtykiet = 0;
    size_t pojemnoscEtykiet = 0;

    while ((linia = pobierzNastepnaPoprawnaLinie(wejscie)) != NULL) {
        if (linia[0] == '<' || czyRowne(linia, "END")) {
            break;
        }
        if (etykietyKrawedzi == NULL || liczbaEtykiet >= pojemnoscEtykiet) {
            size_t nowaPojemnosc = (pojemnoscEtykiet == 0) ? 8 : pojemnoscEtykiet * 2;
            char **nowaTablica = realloc(etykietyKrawedzi, nowaPojemnosc * sizeof(char *));
            if (nowaTablica == NULL) {
                free(linia);
                zwolnijTabliceNapisow(etykietyKrawedzi, liczbaEtykiet);
                Graf_zniszcz(graf);
                return NULL;
            }
            etykietyKrawedzi = nowaTablica;
            pojemnoscEtykiet = nowaPojemnosc;
        }
        etykietyKrawedzi[liczbaEtykiet++] = linia;
    }

    // 4. Definicje krawędzi <x,y>
    size_t indeksKrawedzi = 0;
    while (linia != NULL) {
        if (czyRowne(linia, "END")) {
            free(linia);
            break;
        }

        if (linia[0] == '<') {
            char *przecinek = strchr(linia, ',');
            char *zamkniecie = strchr(linia, '>');
            if (przecinek != NULL && zamkniecie != NULL && przecinek < zamkniecie) {
                *przecinek = '\0';
                *zamkniecie = '\0';
                char *uStr = linia + 1;
                char *vStr = przecinek + 1;
                przytnijBialeZnaki(uStr);
                przytnijBialeZnaki(vStr);

                const char *etykieta = (etykietyKrawedzi != NULL && indeksKrawedzi < liczbaEtykiet)
                                           ? etykietyKrawedzi[indeksKrawedzi]
                                           : NULL;
                if (!Graf_dodajKrawedz(graf, uStr, vStr, etykieta)) {
                    fprintf(stderr, "Uwaga: Pominieto krawedz <%s,%s> (nieznany wierzcholek lub blad pamieci).\n", uStr, vStr);
                }
                indeksKrawedzi++;
            }
        }
        free(linia);
        linia = pobierzNastepnaPoprawnaLinie(wejscie);
    }

    zwolnijTabliceNapisow(etykietyKrawedzi, liczbaEtykiet);

    if (!Graf_przebudujReprezentacje(graf)) {
        Graf_zniszcz(graf);
        return NULL;
    }

    return graf;
}

void GrafIO_wypiszPodsumowanie(const Graf *graf) {
    if (graf == NULL) return;
    printf("TITLE=%s\n", Graf_tytul(graf));
    printf("GRAPHTYPE=%s\n", Graf_typ(graf) == GRAF_SKIEROWANY ? "DIRECTED" : "UNDIRECTED");
    printf("|V|=%zu, |E|=%zu\n\n", Graf_liczbaWierzcholkow(graf), Graf_liczbaKrawedzi(graf));
}

void GrafIO_wypiszMacierzSasiedztwa(const Graf *graf) {
    if (!Graf_maMacierzSasiedztwa(graf)) return;
    size_t n = Graf_liczbaWierzcholkow(graf);

    printf("--- Macierz sasiedztwa ---\n    ");
    for (size_t i = 0; i < n; i++) {
        printf("%4s", Graf_etykietaWierzcholka(graf, i));
    }
    printf("\n");

    for (size_t i = 0; i < n; i++) {
        printf("%4s", Graf_etykietaWierzcholka(graf, i));
        for (size_t j = 0; j < n; j++) {
            printf("%4d", Graf_wartoscSasiedztwa(graf, i, j));
        }
        printf("\n");
    }
    printf("\n");
}

void GrafIO_wypiszMacierzIncydencji(const Graf *graf) {
    if (!Graf_maMacierzIncydencji(graf)) return;
    size_t n = Graf_liczbaWierzcholkow(graf);
    size_t m = Graf_liczbaKrawedzi(graf);

    printf("--- Macierz incydencji ---\n    ");
    for (size_t e = 0; e < m; e++) {
        printf("%4s", Graf_etykietaKrawedzi(graf, e));
    }
    printf("\n");

    for (size_t i = 0; i < n; i++) {
        printf("%4s", Graf_etykietaWierzcholka(graf, i));
        for (size_t e = 0; e < m; e++) {
            printf("%4d", Graf_wartoscIncydencji(graf, i, e));
        }
        printf("\n");
    }
    printf("\n");
}

void GrafIO_wypiszListeIncydencji(const Graf *graf) {
    if (graf == NULL) return;
    size_t n = Graf_liczbaWierzcholkow(graf);

    printf("--- Lista incydencji wierzcholkow ---\n");
    for (size_t i = 0; i < n; i++) {
        printf("[%s] -> ", Graf_etykietaWierzcholka(graf, i));
        const WezelListy *obecny = Graf_pierwszyIncydentny(graf, i);
        while (obecny != NULL) {
            size_t cel = WezelListy_indeksCelu(obecny);
            size_t kr = WezelListy_indeksKrawedzi(obecny);
            printf("%s (%s) -> ",
                   Graf_etykietaWierzcholka(graf, cel),
                   Graf_etykietaKrawedzi(graf, kr));
            obecny = WezelListy_nastepny(obecny);
        }
        printf("NULL\n");
    }
    printf("\n");
}