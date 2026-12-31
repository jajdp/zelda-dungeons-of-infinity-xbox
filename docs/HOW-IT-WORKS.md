# How it works

*(Español: [HOW-IT-WORKS.es.md](HOW-IT-WORKS.es.md))*

## The way there, script by script

| Script | What it does |
|---|---|
| `preparar.ps1` | Fetches the game's code at its commit and puts `patches/01-xbox.patch` in it; downloads the original game from PortMaster, SDL2 and Mesa already built for the console, and clang |
| `compilar.ps1` | Builds the game for the console (`construir.py`): the same files as its author's CMake, less the four that talk to parts of Windows the console does not have, and plus the ones in `src/` |
| `empaquetar.ps1` | Puts the program, the libraries and the original game together, with your certificate's name and the version in the manifest; draws the images that are missing (`imagenes.ps1`), and packages and signs |

What they share is in `comun.ps1`: where each thing goes, how Visual Studio and Python are found, and how each step leaves its log.

## The pieces

*Dungeons of Infinity* was a GameMaker game, by Justin Bohemier. saschb2b wrote a new engine for it in C++, which draws the rooms in 3D with
OpenGL. The rules are still the GameMaker scripts, which are turned into C++ as it is built. The pictures and the sounds are not in the code:
they are read from the original game, `zeldadoi.port`.

The Xbox has no OpenGL, only Direct3D 12. **Mesa** turns one into the other as the game runs, and **SDL2** brings the window, the controller
and the sound. The rest is what a PC program takes for granted and the console does not do, and `src/main.cpp` takes care of that:

| The game expects | On the console | What is done |
|---|---|---|
| The `main()` to be its own | It is the system's | Its own changes its name, and is called from the other one |
| To read and write next to the program | That folder is read-only | It reads the original game from it, and what it writes goes to `LocalState` |
| A window of the size it asks for | The console pays no attention, SDL believes it did, and the game draws in a corner | It is asked for the real size of the screen |
| To show frames from the first one on | With Mesa, showing the first ones leaves OpenGL unable to create anything else | The first 32 are not shown |
| Waits of a millisecond | `Sleep` goes in steps of up to 15 | A precise timer |
| To know how much memory there is | SDL answers 0, and with less than 4 GB the game gets nothing ready on a second thread | It is given what the console lets it use: 5 GB |
| What it writes to be seen | There is nowhere | It goes to files: [What it leaves on the console](#what-it-leaves-on-the-console) |

`src/uwp.h` goes in front of the files of the game that use SDL, and changes those calls for ours. `src/sistema.cpp` puts the least that will do
in the place of the four files left out.

The compiler is clang because the code is written for GCC, and the console wants programs made the way Visual C++ makes them. clang
understands the first and does the second.

## The shaders, made again on every start

On a PC, the graphics driver keeps the shaders it compiles. **The one on the Xbox keeps nothing**, and asking it for what it compiled, to keep
it elsewhere, brings it down. The ones of this game are huge: the one that draws the rooms takes up to 13 seconds on a Series X. On entering
the castle the screen stayed black for 21 seconds, and it was like that on every start.

What is kept, then, is not the result but what it is made of: the code that Mesa gives it, its signature and its settings. Those are the
**recipes**, `LocalState\recetas.bin` (`src/recetas.cpp`). The first time something shows up, the console takes note of it. From the next
start on, five low-priority threads compile them all while “Loading” is on the screen, and the game finds them done. Neither the game nor Mesa
notices: two functions of the Direct3D 12 table are changed.

Measured on a Series S with the package that comes out of the guide: the first time, “Loading” lasts 11 seconds, and on entering the castle the
picture stops for almost 2. From the second one on, the ones it had taken note of are made in 6 seconds while “Loading” is on the screen, which
goes down to 7, and where one has already been it stops no more. On a Series X, with its own made, the 21 seconds of the castle become a quarter
of a second.

- If the game needs one that is half done, it waits for it to finish instead of starting it again.
- If it is closed while they are being made, on the next start they are not made ahead: that way a bad one would not keep it from opening.
- The game itself knows how to get shaders ready in a second OpenGL context, but on Windows it only does so with AMD cards. The patch turns it on
  for the console too, and adds the ones for the camera behind Link, which are another 46.

**To not have even that first time** on a second console of the same model, or after removing the game: with it closed, download that file with
the portal, leave it as `package\datos\XBOX_SCARLETT_AN\recetas.bin` if it came from a Series X, or as `package\datos\XBOX_SCARLETT_LO\recetas.bin`
if it came from a Series S, and `empaquetar.ps1` puts it in the package. Each model has its own because they draw with a different quality. ⚠ They
have compiled code inside, and that is why Git does not look at them: they are for you.

## The quality on each console

The first time it is opened, the game draws some test pictures, measures how long they take and chooses its quality. On the console that
measurement fell together with the compiling of the shaders, and came out too low. The package already brings the right result, measured with
everything compiled: **High** on the Series X and **Medium** on the Series S (`package/datos`). The options still say **Automatic**, and it can be
changed.

## No network at all

The game on a PC looks for new versions, can send statistics and lets you play over the internet. Here it does none of that: the files that
download are left out, and the package does not even ask for permission to use the network. **Updates** says that this device cannot look for
them by itself.

## Going back to where you were

Developer Mode ends the game a while after going out to Home. Here nothing had to be added: the game saves by itself at the start of each floor,
and **Continue** goes back to that point. What you did from there on is lost, if you did not save at a tent.

## How it runs

Measured on 2026-12-30, at 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Frames per second | 59.9 | 59.9 |
| Quality | Medium | High |
| “Loading” up to the title, with the recipes noted down | 5–8 s | 11–13 s |
| How long it stops on entering the castle: without recipes, and with them | 2 s; 0.18 s | 21 s; 0.26 s |
| Four players on the same screen | 59.7–59.9 | 59.5–59.9 |
| With the camera behind Link | 58.7–59.9 | 58.5–59.6 |

The heaviest place is the village, halfway down, with the camera behind Link: on the Series X it drops now and then to 41, with an average of 56,
and the game itself goes over to drawing at 1536×864. The first time that camera draws on each start, the picture stops for up to two seconds.

On a Series S, some two seconds after the first frame there is one that takes half a second: it is the console's, and other games measured the
same.

## What it leaves on the console

In `LocalState`, which the portal's **File explorer** shows:

| | |
|---|---|
| `savedata\` | Your saves, your records, and `options.ini`, with the settings |
| `recetas.bin` | The recipes of the shaders. It can be removed: they are made again as you play |
| `log.txt` and `log-before.txt` | What the game says about itself: the quality, each floor and how long it takes. The last one, and the one before |
| `arranque.txt` and `arranque-anterior.txt` | The start step by step, and the crashes, with the place in the code |
| `ritmo.txt` and `ritmo-anterior.txt` | Every 10 seconds, how many frames per second it was running at and how long the longest one took |
| `salida.txt` and `errores.txt` | What the game writes for whoever programs it |

The places that come up in `arranque.txt` (`beyond.exe+0x…`) are looked up in `compilado\beyond.map`.

## Switches for testing

Two text files in `LocalState`. Without them, everything is the way it should be:

- `argumentos.txt`, with an option of the game on each line.
- `entorno.txt`, with variables, one per line: `GALLIUM_HUD=fps` shows Mesa's counter.

## How it was verified

**The recipe.** The guide was followed from an empty folder, with the PowerShell that comes with Windows, and the package that came out was
installed and opened on a Series S. The program is the same one that was tested before on both consoles: in the linker maps, its 87,679 symbols
have the same names and are in the same places.

**The whole game**, with the automatic player its author uses to test it. It goes in a separate build, which also runs the clock of the
game at four times its speed. It finished it five times, twice on the Series S and three times on the Series X, two of them with the usual camera
and three with the one behind Link: all 13 floors up to defeating the last boss, without a single error.

**At normal speed**, on a Series X and a Series S, with keys sent from a PC and pictures of the screen:

| Test | Detail |
|---|---|
| From the title to playing | The menus, a new adventure, the forest and the castle, in Spanish |
| The camera behind Link | Chosen in the options and from the start |
| Four players | On the same screen, with simulated controllers |
| Closing it and coming back | **Continue** goes back to the start of the floor |

**With a controller**, one person has played the start of an adventure on the Series S, and it goes well.

**Not tested on the console:** a whole adventure played by hand, the sound compared with the PC game's, saving by hand at a tent, and French,
German and Portuguese. Nor, on the Series X, a real controller.
