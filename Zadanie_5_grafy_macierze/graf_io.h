#ifndef GRAF_IO_H
#define GRAF_IO_H

#include "graf.h"
#include <stdio.h>

Graf *GrafIO_wczytajZeStrumienia(FILE *wejscie);

void GrafIO_wypiszPodsumowanie(const Graf *graf);
void GrafIO_wypiszMacierzSasiedztwa(const Graf *graf);
void GrafIO_wypiszMacierzIncydencji(const Graf *graf);
void GrafIO_wypiszListeIncydencji(const Graf *graf);

#endif