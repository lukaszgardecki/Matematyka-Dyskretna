cmake_minimum_required(VERSION 4.0)
project(Zadanie_5_grafy_macierze C)

set(CMAKE_C_STANDARD 11)

add_executable(Zadanie_5_grafy_macierze main.c
        graf.h
        graf.c
        macierz.c
        macierz.h
        graf_io.h
        graf_io.c)
