# Building and installing it

*(Español: [INSTALL.es.md](INSTALL.es.md))*

From an empty folder to the game on the console. It was followed that way, with the commands on this page, before publishing it.
Steps 2, 3 and 5 take a few minutes, and most of that is the download, some 340 MB. No ROM is needed.

## 1. What the PC needs

| | |
|---|---|
| **Windows** | 10 or 11, 64-bit, and some 2 GB free on the drive you build on |
| **[Git](https://git-scm.com/downloads/win)** | Any recent version |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 or newer |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Community is enough, and free. In its installer: the **Desktop development with C++** workload, and under **Individual components**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), which its search box finds by name |

If something is missing, the scripts stop at once and say what. What they say is in Spanish.

**All the commands on this page go in the same place:**

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From the folder made for this, `C:\zdoi`.

## 2. Downloading everything

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. These lines make the folder, `C:\zdoi`, and go into it.

```powershell
mkdir C:\zdoi
cd C:\zdoi
git clone https://github.com/jajdp/zelda-dungeons-of-infinity-xbox
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\preparar.ps1
```

The folder can be another one, as long as its path is short and **has no spaces**.

`preparar.ps1` brings the game's code and puts our changes on it; downloads the original game from PortMaster, where the pictures and the
sounds come from, which is what the game itself does on a PC the first time it is opened; and downloads what it is built with: clang, and
SDL2 and Mesa already built for the console.

**It went well if** it ends with a green line, `todo listo en C:\zdoi`. If it is cut short, run it again: what is already there
stays as it is.

## 3. Building the game

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\zdoi` (type `cd C:\zdoi` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\compilar.ps1
```

They are some 850 files: a couple of minutes on a PC with many cores, and quite a bit longer on a modest one.

**It went well if** the last line starts with `listo: C:\zdoi\compilado\beyond.exe`.

## 4. The certificate

A console only installs signed packages, and the signature is yours. **Once and never again**, make a certificate:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From any folder.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

It stays in your Windows user, and the console does not need a copy. If you already made one for another game, the same one will do.

## 5. The package

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\zdoi` (type `cd C:\zdoi` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**It went well if** it ends with `listo: C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_1.0.0.0_x64.msix`. Next to it it leaves
`Microsoft.VCLibs.x64.14.00.appx`, Microsoft's C++ libraries, which the console asks for. If you already had other certificates of
yours, it stops and lists them: choose one with `-Certificado 'CN=My Xbox packages'`.

⚠ That package has the original game inside, with pictures and sounds that have an owner: it is for your consoles, not to be shared.

The package comes out with plain images: the sign for infinity on a blue background. To use your own, see [ASSETS.md](ASSETS.md).

## 6. Installing it

The console has to be in **Developer Mode** ([how to turn it on](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation)),
**with a profile signed in** and its portal on: in **Dev Home**, on the **Home** tab, **Remote Access Settings**, tick
**Enable Xbox Device Portal** and set a user name and a password. Dev Home itself shows the address there.

1. On the PC, open that address in a browser: `https://`, the console's numbers and `:11443` at the end. The browser warns that the
   site is not trusted, because the certificate is the console's own: go on, and type that user name and that password.
2. On **Home**, under **My games & apps**, press **Add**.
3. Choose `C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_1.0.0.0_x64.msix` and press **Next**.
4. As a dependency, choose `C:\zdoi\paquetes\Microsoft.VCLibs.x64.14.00.appx`, and press **Start**.

**It went well if** **Zelda: Dungeons of Infinity and Beyond** shows up in that list. If the console says there is no room, see
[that section](#if-the-console-says-there-is-no-room).

## 7. Playing

**The first time it stops now and then.** The console has to get the game's shaders ready, and they are huge: the picture stands still while a
new one comes up. On entering the castle that is some two seconds on a Series S, and up to twenty on a Series X. It takes note of them, and
from the next time on it gets them all ready when the game is opened, while “Loading” is on the screen —some 7 seconds on a Series S and 12
on a Series X—, and it stops no more ([how](HOW-IT-WORKS.md#the-shaders-made-again-on-every-start)).

**And it goes straight to the forest.** As long as nobody has played or changed anything, pressing a button on the title starts an adventure.
The menu, with the options, comes up when that adventure is over or left.

| What | Xbox controller | USB keyboard |
|---|---|---|
| Walk | The left stick or the D-pad | `W` `A` `S` `D` or the arrows |
| Talk, open, lift | **A** | `K` or `Alt` |
| Sword | **B** | `J` or `Ctrl` |
| Use the item | **X** | `L` or `Z` |
| Map | **Y** | `M` |
| Strafe | **RT** | `Shift` |
| Inventory | **Menu** | `Enter` or `I` |
| Pause | **View** | `Esc` |
| Show or hide the status | Press the right stick | `Tab` or `F1` |

- **The language** is the console's, if the game has it —English, Spanish, French, German or Brazilian Portuguese—, and it is changed in
  **Options**.
- **How many frames per second** is at the top left. It goes away in **Options** → **Display** → **Frame rate**.
- **Saving:** at the tents. Going down to a new floor saves by itself. ⚠ When you die, the adventure is over.
- **Leaving with the Xbox button:** the console closes the game after a while, which is what Developer Mode does. When you open it again,
  **Continue** takes you back to the start of the floor you were on, or to your last tent.
- **Up to four players on the same screen:** with the adventure under way, **Menu** on another controller. Not over the internet: here the
  game connects to nothing.

## 8. Updating it or removing it

**A new package**, with other images or because this recipe has changed: `git -C zelda-dungeons-of-infinity-xbox pull`, and then steps 2
(only its last line), 3 and 5 again, raising the version every time: the console does not take a different package with the same number,
nor a lower one. Close the game and install it on top, as in step 6: the saves and the settings stay.

**Removing it from the console**: in Dev Home, on the game, the **View** button and **Uninstall**. ⚠ It takes **your saves** with it:
they are in `LocalState\savedata`, and the portal's **File explorer** lets you download them first, file by file: **LocalAppData** → the
folder that starts with `ZeldaDungeonsOfInfinity` → `LocalState`.

**From the PC**: delete `C:\zdoi`. And the certificate, if you do not want it for anything else: in `certmgr.msc`, under **Personal**,
and the copy that Windows leaves in **Intermediate Certification Authorities**.

## If the console says there is no room

The first installation of a program goes through a part of the console of only 5 GB, shared by everything you install. If it is almost
full it answers `There is not enough space on the disk` (`0x80070070`), though there is plenty of room everywhere else. Updates go
somewhere else. So a minimal package is installed first, the **seed**, and then the real one, which is already an update:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\zdoi` (type `cd C:\zdoi` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Install `C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_0.9.0.0_x64-semilla.msix` as in step 6, do not open it, and repeat step 6 with the
real package.

## When something goes wrong

| What you see | What it is |
|---|---|
| `A Visual Studio 2022 le falta: …` | That component is not installed: add it with the Visual Studio installer |
| `Falta Python 3.10 o más nuevo` | There is no Python, or it is old. A new Windows comes with a `python` that only opens the Store: that one will not do |
| `La carpeta … lleva espacios` | Your folder has spaces in it: use another one, such as `C:\zdoi` |
| A step whose name starts with `preparar-` fails | There is no connection, or it was cut. Run it again |
| `… no es el archivo que se esperaba` | The download arrived damaged: move that file out of `descargas\` and run `preparar.ps1` again |
| The console rejects the package, or installs it and it is still the old one | The version did not go up: step 5 with a higher `-Version` |
| The game is installed, and opening it does nothing | No profile is signed in on the console: it happens after every restart |
| A room looks very dark | That is how it is: some rooms have no light. The lamp, or **Options** → **Accessibility** → **Light in dark rooms** |
| It looks flat | The 3D view is off: **Options** → **Display** → **HD-2D view** |

What the game says about itself is in `LocalState\arranque.txt` and `LocalState\log.txt`; what it said the time before, in
`arranque-anterior.txt` and `log-before.txt`.
