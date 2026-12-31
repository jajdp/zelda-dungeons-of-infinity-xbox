# Zelda: Dungeons of Infinity and Beyond en Xbox — un port UWP

Cómo coger [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond) 3.0.1, un
juego de mazmorras hecho por aficionados, con los personajes de *A Link to the Past* en píxeles dentro de salas en 3D, y ejecutarlo **en una
Xbox Series X o Series S en modo desarrollador**.

*(English: [README.md](README.md))*

No es un emulador, y **no hace falta ninguna ROM**. Es el programa de su autor, compilado para la consola. Va a 60 FPS a 1080p en las dos,
con la calidad **Alta** en la Series X y **Media** en la Series S.

**Para compilarlo e instalarlo: [docs/INSTALL.es.md](docs/INSTALL.es.md)**, de una carpeta vacía al juego en la consola.

## En qué consola se probó

**En una Xbox Series X y en una Xbox Series S**, las dos en modo desarrollador. El juego trae un jugador automático, y en las dos consolas se
lo pasó entero, los 13 pisos hasta el jefe final, con las dos cámaras. Aparte, manejándolo desde un ordenador con las teclas de un teclado: la
portada, los menús, el bosque, el castillo, cuatro jugadores en la misma pantalla, y cerrarlo y seguir. **Y con un mando, en la Series S, el
principio de una aventura: va bien.** Lo que está probado y lo que no, en [cómo se verificó](docs/HOW-IT-WORKS.es.md#cómo-se-verificó).

Si lo juegas, [di aquí cómo te ha ido](https://github.com/jajdp/zelda-dungeons-of-infinity-xbox/issues).

## Qué hay aquí

| | |
|---|---|
| `tools/` | Tres guiones que van de una carpeta vacía a un paquete firmado: descargan, compilan y empaquetan, con todo en la versión exacta con la que esto se probó. Y los que usan ellos |
| `patches/` | Lo que cambia en el juego, en un solo parche: 27 renglones |
| `src/` | La entrada para la consola, y lo que tiene listos los sombreadores |
| `package/` | El manifiesto, y los ajustes con los que empieza cada consola. No hay nada que editar |
| `docs/` | [El paso a paso](docs/INSTALL.es.md), [cómo funciona](docs/HOW-IT-WORKS.es.md), [las versiones exactas](docs/DEPENDENCIES.es.md) y [las imágenes del paquete](docs/ASSETS.es.md), en inglés y en español |

## Qué **no** hay aquí

Ni el juego, ni sus dibujos ni sus sonidos, ni programa compilado, ni paquete, ni arte, ni certificado de firma, ni ninguna de las bibliotecas
que van en el paquete: los guiones las traen de donde las publican sus autores. Mira [`NOTICE.es.md`](NOTICE.es.md).

## Lo que hace falta antes

| | |
|---|---|
| Un PC | Con Windows 10 u 11, Git, Python 3 y Visual Studio 2022. [INSTALL.es.md](docs/INSTALL.es.md) dice qué partes de él |
| Una Xbox | Series X o Series S, en modo desarrollador |

## Lo que hubo que resolver

Esto es lo que costó tiempo. La receta ya se ocupa de todo:

| | Síntoma | Arreglo |
|---|---|---|
| 1 | La consola solo abre aplicaciones UWP, y no tiene OpenGL | Una entrada propia, con SDL2, y Mesa, que pasa de OpenGL a Direct3D 12 |
| 2 | Al entrar en el castillo, 21 segundos en negro en una Series X, cada vez que se abre el juego | El controlador de la consola no guarda ningún sombreador compilado. Lo que se guarda es de qué está hecho cada uno, y cinco hilos los hacen otra vez mientras se ve «Cargando» |
| 3 | Con la cámara desde atrás, otros 16 segundos casi parado al empezar | Esa cámara tiene sombreadores propios, y el juego los hacía al empezar la aventura. Ahora los hace antes, al abrirlo, si la cámara está elegida |
| 4 | El juego se pone él solo una calidad más baja de la que la consola aguanta | Se mide la primera vez, justo mientras se compilan los sombreadores. El paquete trae ya puesta la que toca en cada modelo |
| 5 | No prepara nada por adelantado | SDL le dice que la consola tiene 0 MB de memoria, y con menos de 4 GB no usa su segundo hilo. Se le da la de verdad |
| 6 | El juego sale en una esquina de la pantalla | SDL se cree la ventana que pidió, aunque la consola le dé otra. Se le pide el tamaño de verdad |
| 7 | Se instala, y no se abre: `0x8027025B` | Las bibliotecas de C++ van como dependencia, y no dentro del paquete |
| 8 | El paquete no cabe, aunque hay sitio | La primera instalación pasa por una zona pequeña de la consola. Entra primero un paquete mínimo, y el de verdad después, como actualización |

[HOW-IT-WORKS.es.md](docs/HOW-IT-WORKS.es.md) tiene el detalle.

## Créditos y licencia

**Casi nada de lo que hace que esto funcione es nuestro.** Este repositorio es una receta que junta el trabajo de otras personas; sin
cualquiera de estas piezas no habría port.

| Qué hace | Quién lo hizo | Licencia |
|---|---|---|
| **[Dungeons of Infinity](https://justinbohemier.wixsite.com/portfolio/game-design)** — el juego: sus reglas, sus salas, sus dibujos y sus sonidos | **Justin Bohemier**, que publicó su código y permitió usarlo para Beyond | la suya; los personajes son de Nintendo |
| **[Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond)** — el motor, el mundo en 3D, la luz, los modos nuevos y el jugador automático: lo que se compila aquí | **saschb2b** y quienes han colaborado | GPL-3.0 |
| **[PortMaster](https://github.com/PortsMaster-MV/PortMaster-MV-New/tree/main/ports/zeldadoi)** — de ahí se baja el juego original | **t0b10**, **Shallow**, **JanTrueno** y **Jeod** | la del juego |
| **[stb_vorbis](https://github.com/nothings/stb)**, **[Input](https://github.com/offalynne/Input)**, **[SNAP](https://github.com/JujuAdams/SNAP)** y **[explode](https://www.gmlscripts.com/script/explode)** — dentro del juego, los que leen música, mandos y textos | **Sean Barrett**; **Juju Adams** y **Alynne Keith**; **GMLscripts.com** | MIT o dominio público; MIT; zlib |
| **[Input Prompts](https://www.kenney.nl)** y **CRT-Lottes** — los dibujos de los botones, y el efecto de televisor antiguo | **Kenney**; **Timothy Lottes** | CC0; dominio público |
| **[Cinzel](https://github.com/NDISCOVER/Cinzel)**, **[Silkscreen](https://github.com/googlefonts/silkscreen)** y otras — las letras | sus autores, que nombran los textos de `licencias\` en el paquete | OFL |
| **[Mesa](https://mesa3d.org)** — el OpenGL de la consola. Lleva **[zlib](https://zlib.net)**, y `dxil.dll`, de Microsoft | los colaboradores de **Mesa**; para UWP, **[aerisarn](https://github.com/aerisarn/mesa-uwp)**; esta compilación, **SternXD**, en [uwp-dep](https://github.com/XboxEmulationHub/uwp-dep). zlib, **Jean-loup Gailly** y **Mark Adler** | MIT; zlib; y las condiciones de Microsoft |
| **[SDL](https://github.com/libsdl-org/SDL)** — ventana, mando y sonido en la consola | **Sam Lantinga** y los colaboradores de SDL; compilada para la consola por **Daniel Worley**, en [uwp-dep](https://github.com/worleydl/uwp-dep) | zlib |
| **[llvm-mingw](https://github.com/mstorsjo/llvm-mingw)** — el compilador. No va en el paquete | **Martin Storsjö** y los colaboradores de LLVM | cada pieza, la suya |

**La entrada para la consola, los guiones y esta documentación** son de **Recompilaciones**, bajo la misma licencia que el juego, la
[GPL-3.0](LICENSE).

Ninguna de estas personas hizo esta versión para la Xbox. Si algo falla en la consola,
[dilo aquí](https://github.com/jajdp/zelda-dungeons-of-infinity-xbox/issues), y no a ellas.

*The Legend of Zelda* es © Nintendo. Este proyecto no está afiliado con ellos, ni con Microsoft, ni con los autores de los proyectos de
arriba, y no distribuye nada que les pertenezca: mira [`NOTICE.es.md`](NOTICE.es.md). Los titulares de derechos pueden escribir a
**jajdpmail@gmail.com**.
