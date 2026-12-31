# Cómo funciona

*(English: [HOW-IT-WORKS.md](HOW-IT-WORKS.md))*

## El camino, guion por guion

| Guion | Qué hace |
|---|---|
| `preparar.ps1` | Trae el código del juego en su commit y le pone `patches/01-xbox.patch`; baja de PortMaster el juego original, y SDL2 y Mesa ya compiladas para la consola, y clang |
| `compilar.ps1` | Compila el juego para la consola (`construir.py`): los mismos archivos que el CMake de su autor, menos los cuatro que hablan con partes de Windows que la consola no tiene, y más los de `src/` |
| `empaquetar.ps1` | Junta el programa, las bibliotecas y el juego original, con el nombre de tu certificado y la versión en el manifiesto; dibuja las imágenes que falten (`imagenes.ps1`), y empaqueta y firma |

Lo que comparten está en `comun.ps1`: dónde va cada cosa, cómo se encuentran Visual Studio y Python, y cómo deja cada paso su registro.

## Las piezas

*Dungeons of Infinity* era un juego de GameMaker, de Justin Bohemier. saschb2b escribió para él un motor nuevo en C++, que dibuja las salas en
3D con OpenGL. Las reglas siguen siendo los guiones de GameMaker, que al compilar se pasan a C++. Los dibujos y los sonidos no están en el
código: se leen del juego original, `zeldadoi.port`.

La Xbox no tiene OpenGL, solo Direct3D 12. **Mesa** pasa de uno a otro mientras se juega, y **SDL2** pone la ventana, el mando y el sonido.
Lo demás es lo que un programa de PC da por hecho y la consola no hace, y de eso se ocupa `src/main.cpp`:

| El juego espera | En la consola | Qué se hace |
|---|---|---|
| Que el `main()` sea suyo | Es del sistema | El suyo cambia de nombre, y se le llama desde el otro |
| Leer y escribir al lado del programa | Esa carpeta es de solo lectura | El juego original lo lee de ella, y lo que escribe va a `LocalState` |
| Una ventana del tamaño que pide | La consola no hace caso, SDL se lo cree y el juego dibuja en una esquina | Se pide el tamaño de verdad de la pantalla |
| Enseñar imágenes desde la primera | Con Mesa, enseñar las primeras deja a OpenGL sin poder crear nada más | Las 32 primeras no se enseñan |
| Esperas de un milisegundo | `Sleep` va a saltos de hasta 15 | Un temporizador de precisión |
| Saber cuánta memoria hay | SDL contesta 0, y con menos de 4 GB el juego no prepara nada en un segundo hilo | Se le da la que la consola deja usar: 5 GB |
| Que se vea lo que escribe | No hay dónde | Va a archivos: [Lo que deja en la consola](#lo-que-deja-en-la-consola) |

`src/uwp.h` va delante de los archivos del juego que usan SDL, y cambia esas llamadas por las nuestras. `src/sistema.cpp` pone lo mínimo en
lugar de los cuatro archivos que se quedan fuera.

El compilador es clang porque el código está escrito para GCC, y la consola pide programas hechos a la manera de Visual C++. clang entiende
lo primero y hace lo segundo.

## Los sombreadores, hechos otra vez en cada arranque

En un PC, el controlador gráfico guarda los sombreadores que compila. **El de la Xbox no guarda nada**, y pedirle lo compilado para guardarlo
aparte lo tumba. Los de este juego son enormes: el que dibuja las salas tarda hasta 13 segundos en una Series X. Al entrar en el castillo la
pantalla se quedaba 21 segundos en negro, y era así en cada arranque.

Lo que se guarda, entonces, no es el resultado sino de qué está hecho: el código que le da Mesa, su firma y sus ajustes. Son las
**recetas**, `LocalState\recetas.bin` (`src/recetas.cpp`). La primera vez que sale algo, la consola lo apunta. Desde el arranque
siguiente, cinco hilos de poca prioridad las compilan todas mientras se ve «Cargando», y el juego se las encuentra hechas. Ni él ni Mesa se
enteran: se cambian dos funciones de la tabla de Direct3D 12.

Medido en una Series S con el paquete que sale de la guía: la primera vez, «Cargando» dura 11 segundos, y al entrar en el castillo la imagen se
para casi 2. Desde la segunda, las que había apuntado se hacen en 6 segundos mientras se ve «Cargando», que baja a 7, y donde ya se estuvo no se
para más. En una Series X, con las suyas hechas, los 21 segundos del castillo se quedan en un cuarto de segundo.

- Si el juego necesita una que está a medias, espera a que termine en vez de empezarla otra vez.
- Si se cierra mientras se están haciendo, en el arranque siguiente no se adelantan: así una mala no impediría abrirlo.
- El propio juego sabe preparar sombreadores en un segundo contexto de OpenGL, pero en Windows solo lo hace con las tarjetas de AMD. El parche lo
  enciende también en la consola, y añade los de la cámara desde atrás, que son otros 46.

**Para no tener ni esa primera vez** en una segunda consola del mismo modelo, o después de quitar el juego: con él cerrado, baja ese archivo con
el portal, déjalo como `package\datos\XBOX_SCARLETT_AN\recetas.bin` si salió de una Series X, o `package\datos\XBOX_SCARLETT_LO\recetas.bin` si
salió de una Series S, y `empaquetar.ps1` lo mete en el paquete. Cada modelo lleva las suyas porque dibujan con distinta calidad. ⚠ Llevan
dentro código compilado, y por eso Git no las mira: son para ti.

## La calidad de cada consola

La primera vez que se abre, el juego dibuja unas imágenes de prueba, mide lo que tardan y elige su calidad. En la consola esa medida coincidía con
la compilación de los sombreadores, y salía demasiado baja. El paquete trae ya puesto el resultado bueno, medido con todo compilado: **Alta** en
la Series X y **Media** en la Series S (`package/datos`). En las opciones sigue saliendo **Automática**, y se puede cambiar.

## Nada de red

El juego del PC busca versiones nuevas, puede mandar estadísticas y deja jugar por internet. Aquí no hace nada de eso: los archivos que
descargan se quedan fuera, y el paquete ni siquiera pide permiso para usar la red. **Actualizaciones** dice que este dispositivo no puede
buscarlas solo.

## Volver a donde estabas

El modo desarrollador termina el juego un rato después de salir a la pantalla de inicio. Aquí no hubo que añadir nada: el juego guarda solo al
empezar cada piso, y **Continuar** vuelve a ese punto. Lo que hiciste desde ahí se pierde, si no guardaste en un campamento.

## Cómo va

Medido el 2026-12-30, a 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Imágenes por segundo | 59,9 | 59,9 |
| Calidad | Media | Alta |
| «Cargando» hasta la portada, con las recetas apuntadas | 5–8 s | 11–13 s |
| Lo que se para al entrar en el castillo: sin recetas, y con ellas | 2 s; 0,18 s | 21 s; 0,26 s |
| Cuatro jugadores en la misma pantalla | 59,7–59,9 | 59,5–59,9 |
| Con la cámara desde atrás | 58,7–59,9 | 58,5–59,6 |

El sitio más pesado es la aldea, a mitad de camino, con la cámara desde atrás: en la Series X baja a ratos hasta 41, con una media de 56, y el
juego se pone solo a dibujar a 1536×864. La primera vez que esa cámara dibuja en cada arranque, la imagen se para hasta dos segundos.

En una Series S, unos dos segundos después de la primera imagen hay una que tarda medio segundo: es de la consola, y se midió igual con otros
juegos.

## Lo que deja en la consola

En `LocalState`, que enseña el **File explorer** del portal:

| | |
|---|---|
| `savedata\` | Tus partidas, tus récords y `options.ini`, con los ajustes |
| `recetas.bin` | Las recetas de los sombreadores. Se puede quitar: se hacen otra vez según se juega |
| `log.txt` y `log-before.txt` | Lo que cuenta el juego de sí mismo: la calidad, cada piso y lo que tarda. El último, y el de antes |
| `arranque.txt` y `arranque-anterior.txt` | El arranque paso a paso, y las caídas, con el sitio del código |
| `ritmo.txt` y `ritmo-anterior.txt` | Cada 10 segundos, a cuántas imágenes por segundo iba y cuánto tardó la más larga |
| `salida.txt` y `errores.txt` | Lo que escribe el juego para quien lo programa |

Los sitios que salen en `arranque.txt` (`beyond.exe+0x…`) se buscan en `compilado\beyond.map`.

## Interruptores para hacer pruebas

Dos archivos de texto en `LocalState`. Sin ellos, todo está como tiene que estar:

- `argumentos.txt`, con una opción del juego en cada renglón.
- `entorno.txt`, con variables, una por renglón: `GALLIUM_HUD=fps` pone el contador de Mesa.

## Cómo se verificó

**La receta.** Se siguió la guía desde una carpeta vacía, con la PowerShell que trae Windows, y el paquete que salió se instaló y se abrió en
una Series S. El programa es el mismo que se probó antes en las dos consolas: en los mapas del enlazador, sus 87.679 símbolos tienen el mismo
nombre y están en el mismo sitio.

**El juego entero**, con el jugador automático que su autor usa para sus propias pruebas. Va en una compilación aparte, que además pone el reloj del
juego a cuatro veces su velocidad. Se lo pasó cinco veces, dos en la Series S y tres en la Series X, dos con la cámara de siempre y tres con la de
detrás: los 13 pisos hasta vencer al jefe final, sin ningún error.

**A velocidad normal**, en una Series X y una Series S, con teclas mandadas desde un PC y fotos de la pantalla:

| Prueba | Detalle |
|---|---|
| De la portada a jugar | Los menús, la aventura nueva, el bosque y el castillo, en español |
| Cámara desde atrás | Elegida en las opciones y desde el arranque |
| Cuatro jugadores | En la misma pantalla, con mandos simulados |
| Cerrarlo y volver | **Continuar** vuelve al principio del piso |

**Con un mando**, una persona ha jugado el principio de una aventura en la Series S, y va bien.

**Sin probar en la consola:** una aventura entera jugada a mano, el sonido comparado con el del juego de PC, guardar a mano en un campamento, y
el francés, el alemán y el portugués. Tampoco, en la Series X, un mando de verdad.
