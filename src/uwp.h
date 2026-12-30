// Va delante de los archivos del juego que hablan con SDL (-include). Cambia cuatro llamadas que en la consola no sirven
// tal cual, sin tocar el código del juego: lo que hay detrás de los nombres Uwp_ está en main.cpp.
#pragma once
#include <SDL.h>

extern "C" {
SDL_Window *Uwp_Ventana(const char *titulo, int x, int y, int ancho, int alto, Uint32 opciones);
void Uwp_Presenta(SDL_Window *ventana);
void Uwp_Espera(Uint32 ms);
int Uwp_Memoria(void);
}
#define SDL_CreateWindow Uwp_Ventana
#define SDL_GL_SwapWindow Uwp_Presenta
#define SDL_Delay Uwp_Espera
#define SDL_GetSystemRAM Uwp_Memoria
