// Los sombreadores, compilados por adelantado (docs/HOW-IT-WORKS)
#pragma once
#include <string>

// Antes de crear el contexto de OpenGL. `semilla` son las recetas que trae el paquete, y `propias` las que esta consola
// va añadiendo; si no hay ninguna de las dos, se compila sobre la marcha y quedan para la próxima vez.
void Recetas_Abre(const std::wstring &semilla, const std::wstring &propias);
// Con la ventana ya abierta: si los hilos empiezan antes, la consola tarda siete segundos en darla.
void Recetas_Enciende(int hilos);
