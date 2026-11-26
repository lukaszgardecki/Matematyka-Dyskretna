#include "graf.h"
#include "graf_io.h"
#include <stdio.h>
#include <string.h>

#if defined(_WIN32) || defined(_WIN64)
    #include <io.h>
    #define jestTerminalem() _isatty(_fileno(stdin))
#else
    #include <unistd.h>
    #define jestTerminalem() isatty(STDIN_FILENO)
#endif

static void zakonczEnterem(const char *komunikat) {
    if (komunikat != NULL) printf("\n%s", komunikat);
    getchar();
}

static void przetworzStrumien(FILE *wejscie) {
    Graf *graf = GrafIO_wczytajZeStrumienia(wejscie);
    if (graf == NULL) {
        printf("Blad wczytywania grafu.\n");
        return;
    }

    GrafIO_wypiszPodsumowanie(graf);
    GrafIO_wypiszMacierzSasiedztwa(graf);
    GrafIO_wypiszMacierzIncydencji(graf);
    GrafIO_wypiszListeIncydencji(graf);

    Graf_zniszcz(graf);
}

int main(void) {
    if (jestTerminalem()) {
        char sciezka[512];
        printf("Podaj sciezke do pliku: ");
        fflush(stdout);

        if (fgets(sciezka, sizeof(sciezka), stdin) == NULL) return 1;
        sciezka[strcspn(sciezka, "\r\n")] = '\0';

        FILE *plik = fopen(sciezka, "r");
        if (plik == NULL) {
            printf("Nie mozna otworzyc pliku.\n");
            return 1;
        }

        przetworzStrumien(plik);
        fclose(plik);

        zakonczEnterem("Nacisnij Enter, aby zakonczyc...");
    } else {
        przetworzStrumien(stdin);
    }

    return 0;
}