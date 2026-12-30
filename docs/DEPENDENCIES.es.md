# Dependencias

*(English: [DEPENDENCIES.md](DEPENDENCIES.md))*

## Lo que traen los guiones, y en qué versión

`preparar.ps1` trae el juego y las bibliotecas en esos commits exactos, y comprueba lo demás por su SHA-256.

| | Versión |
|---|---|
| [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond), el código del juego | 3.0.1, commit `e5ba464f`. GPL-3.0; lo que lleva dentro de otras personas, cada cosa con su licencia, en `platforms/licenses` |
| *Dungeons of Infinity*, el juego original | `zeldadoi.port`, del [paquete de PortMaster](https://github.com/PortsMaster-MV/PortMaster-MV-New/releases/tag/2024-12-03_1532) del 2024-12-03. SHA-256 `df37214a5b1dd7e91050a4df686103ade56b53c935792ada0f96766c4413cade` |
| SDL2 2.28.5, ya compilada para la consola | De [worleydl/uwp-dep](https://github.com/worleydl/uwp-dep), commit `0ec87d24`. zlib |
| Mesa 25.2.6, ya compilada para la consola | De [XboxEmulationHub/uwp-dep](https://github.com/XboxEmulationHub/uwp-dep), commit `b794346c`. MIT; viene con zlib, y con `dxil.dll`, de Microsoft, con las condiciones de Microsoft |
| [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), de donde salen el compilador y el enlazador. No va en el paquete | 20260616, con clang 22.1.8 |

**Con otra versión del juego**, lo que puede no encajar es `patches/01-xbox.patch`: son 27 renglones en siete archivos. Y si cambian sus
sombreadores, las recetas que hubiera juntado la consola dejan de servir, y se hacen otras. Aquí nadie lo ha probado.

## Lo que pones tú

| | |
|---|---|
| Visual Studio 2022 | Con **Desktop development with C++** y **Universal Windows Platform tools**. De ahí salen las bibliotecas y las cabeceras de la consola, y `makeappx` y `signtool` |
| Git | Cualquier versión reciente |
| Python | 3.10 o más nuevo. No se le instala nada |
| PowerShell | La **5.1** que trae Windows. Las órdenes llevan `-ExecutionPolicy Bypass` porque un Windows recién puesto no ejecuta guiones |
| Una Xbox | En **modo desarrollador**, con un perfil iniciado |
