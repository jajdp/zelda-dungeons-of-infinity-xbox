# Zelda: Dungeons of Infinity and Beyond on Xbox — a UWP port

How to take [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond) 3.0.1, a
dungeon game made by fans, with the characters of *A Link to the Past* in pixels inside rooms in 3D, and run it **on an Xbox Series X or
Series S in Developer Mode**.

*(Español: [README.es.md](README.es.md))*

It is not an emulator, and **no ROM is needed**. It is its author's program, built for the console. It runs at 60 FPS at 1080p on both,
with the quality on **High** on the Series X and on **Medium** on the Series S.

**To build it and install it: [docs/INSTALL.md](docs/INSTALL.md)**, from an empty folder to the game on the console.

## Which console it was tested on

**On an Xbox Series X and on an Xbox Series S**, both in Developer Mode. The game comes with an automatic player, and on both consoles it
finished the whole game, all 13 floors up to the last boss, with both cameras. Apart from that, driven from a computer with the keys of a
keyboard: the title, the menus, the forest, the castle, four players on the same screen, and closing it and going on. **And with a controller,
on the Series S, the start of an adventure: it goes well.** What is tested and what is not is in
[how it was verified](docs/HOW-IT-WORKS.md#how-it-was-verified).

If you play it, [say here how it went](https://github.com/jajdp/zelda-dungeons-of-infinity-xbox/issues).

## What is here

| | |
|---|---|
| `tools/` | Three scripts that go from an empty folder to a signed package: they download, build and package, with everything in the exact version this was tested with. And the ones they use |
| `patches/` | What changes in the game, in a single patch: 27 lines |
| `src/` | The entry point for the console, and what keeps the shaders ready |
| `package/` | The manifest, and the settings each console starts with. There is nothing to edit |
| `docs/` | [Step by step](docs/INSTALL.md), [how it works](docs/HOW-IT-WORKS.md), [the exact versions](docs/DEPENDENCIES.md) and [the images of the package](docs/ASSETS.md), in English and in Spanish |

## What is **not** here

Not the game, nor its pictures or its sounds, no built program, no package, no art, no signing certificate, and none of the libraries that go
in the package: the scripts bring them from where their authors publish them. See [`NOTICE.md`](NOTICE.md).

## What you need first

| | |
|---|---|
| A PC | With Windows 10 or 11, Git, Python 3 and Visual Studio 2022. [INSTALL.md](docs/INSTALL.md) says which parts of it |
| An Xbox | Series X or Series S, in Developer Mode |

## What it had to solve

This is what took the time. The recipe already takes care of all of it:

| | Symptom | Fix |
|---|---|---|
| 1 | The console only opens UWP apps, and has no OpenGL | An entry point of its own, with SDL2, and Mesa, which goes from OpenGL to Direct3D 12 |
| 2 | On entering the castle, 21 seconds of black screen on a Series X, every time the game is opened | The console's driver keeps no compiled shader. What is kept is what each one is made of, and five threads make them again while "Loading" is on the screen |
| 3 | With the camera behind Link, another 16 seconds almost stopped at the start | That camera has shaders of its own, and the game made them when the adventure began. Now it makes them before, when it is opened, if that camera is chosen |
| 4 | The game gives itself a lower quality than the console can take | It measures itself the first time, just while the shaders are being compiled. The package already brings the right one for each model |
| 5 | It gets nothing ready ahead of time | SDL tells it that the console has 0 MB of memory, and with less than 4 GB it does not use its second thread. It is given the real figure |
| 6 | The game shows up in a corner of the screen | SDL believes in the window it asked for, though the console gives it another one. It is asked for the real size |
| 7 | It installs, and does not open: `0x8027025B` | The C++ libraries go as a dependency, and not inside the package |
| 8 | The package does not fit, though there is room | The first installation goes through a small part of the console. A minimal package goes in first, and the real one after it, as an update |

[HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) has the detail.

## Credits and license

**Almost nothing of what makes this work is ours.** This repository is a recipe that brings together other people's work; without any one of
these pieces there would be no port.

| What it does | Who made it | License |
|---|---|---|
| **[Dungeons of Infinity](https://justinbohemier.wixsite.com/portfolio/game-design)** — the game: its rules, its rooms, its pictures and its sounds | **Justin Bohemier**, who released its source and allowed Beyond to use it | the author's own; the characters are Nintendo's |
| **[Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond)** — the engine, the world in 3D, the light, the new modes and the automatic player: what is built here | **saschb2b** and those who have contributed | GPL-3.0 |
| **[PortMaster](https://github.com/PortsMaster-MV/PortMaster-MV-New/tree/main/ports/zeldadoi)** — where the original game is downloaded from | **t0b10**, **Shallow**, **JanTrueno** and **Jeod** | the game's |
| **[stb_vorbis](https://github.com/nothings/stb)**, **[Input](https://github.com/offalynne/Input)**, **[SNAP](https://github.com/JujuAdams/SNAP)** and **[explode](https://www.gmlscripts.com/script/explode)** — inside the game, what reads music, controllers and text | **Sean Barrett**; **Juju Adams** and **Alynne Keith**; **GMLscripts.com** | MIT or public domain; MIT; zlib |
| **[Input Prompts](https://www.kenney.nl)** and **CRT-Lottes** — the pictures of the buttons, and the old television effect | **Kenney**; **Timothy Lottes** | CC0; public domain |
| **[Cinzel](https://github.com/NDISCOVER/Cinzel)**, **[Silkscreen](https://github.com/googlefonts/silkscreen)** and others — the letters | their authors, named in the texts of `licencias\` in the package | OFL |
| **[Mesa](https://mesa3d.org)** — the console's OpenGL. It carries **[zlib](https://zlib.net)**, and `dxil.dll`, from Microsoft | the **Mesa** contributors; for UWP, **[aerisarn](https://github.com/aerisarn/mesa-uwp)**; this build, **SternXD**, in [uwp-dep](https://github.com/XboxEmulationHub/uwp-dep). zlib, **Jean-loup Gailly** and **Mark Adler** | MIT; zlib; and Microsoft's terms |
| **[SDL](https://github.com/libsdl-org/SDL)** — window, controller and sound on the console | **Sam Lantinga** and the SDL contributors; built for the console by **Daniel Worley**, in [uwp-dep](https://github.com/worleydl/uwp-dep) | zlib |
| **[llvm-mingw](https://github.com/mstorsjo/llvm-mingw)** — the compiler. It does not go in the package | **Martin Storsjö** and the LLVM contributors | each piece, its own |

**The entry point for the console, the scripts and this documentation** are by **Recompilaciones**, under the same license as the game, the
[GPL-3.0](LICENSE).

None of these people made this version for the Xbox. If something fails on the console,
[say it here](https://github.com/jajdp/zelda-dungeons-of-infinity-xbox/issues), and not to them.

*The Legend of Zelda* is © Nintendo. This project is not affiliated with them, nor with Microsoft, nor with the authors of the projects
above, and it distributes nothing that belongs to them: see [`NOTICE.md`](NOTICE.md). Rights holders can write to
**jajdpmail@gmail.com**.
