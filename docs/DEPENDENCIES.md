# Dependencies

*(Español: [DEPENDENCIES.es.md](DEPENDENCIES.es.md))*

## What the scripts bring, and in which version

`preparar.ps1` fetches the game and the libraries at those exact commits, and checks the rest by its SHA-256.

| | Version |
|---|---|
| [Dungeons of Infinity and Beyond](https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond), the game's code | 3.0.1, commit `e5ba464f`. GPL-3.0; what it carries of other people, each thing with its own license, in `platforms/licenses` |
| *Dungeons of Infinity*, the original game | `zeldadoi.port`, from the [PortMaster package](https://github.com/PortsMaster-MV/PortMaster-MV-New/releases/tag/2024-12-03_1532) of 2024-12-03. SHA-256 `df37214a5b1dd7e91050a4df686103ade56b53c935792ada0f96766c4413cade` |
| SDL2 2.28.5, already built for the console | From [worleydl/uwp-dep](https://github.com/worleydl/uwp-dep), commit `0ec87d24`. zlib |
| Mesa 25.2.6, already built for the console | From [XboxEmulationHub/uwp-dep](https://github.com/XboxEmulationHub/uwp-dep), commit `b794346c`. MIT; it comes with zlib, and with Microsoft's `dxil.dll`, under Microsoft's terms |
| [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), where the compiler and the linker come from. It is not in the package | 20260616, with clang 22.1.8 |

**With another version of the game**, what may not fit is `patches/01-xbox.patch`: 27 lines in seven files. And if its shaders change, the
recipes the console had gathered are of no use any more, and others are made. Nobody has tried it here.

## What you bring

| | |
|---|---|
| Visual Studio 2022 | With **Desktop development with C++** and **Universal Windows Platform tools**. The console's libraries and headers, `makeappx` and `signtool` come from there |
| Git | Any recent version |
| Python | 3.10 or newer. Nothing is installed in it |
| PowerShell | The **5.1** that comes with Windows. The commands carry `-ExecutionPolicy Bypass` because a fresh Windows does not run scripts |
| An Xbox | In **Developer Mode**, with a profile signed in |
