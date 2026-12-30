# tools/

*(Español: [README.es.md](README.es.md))*

Run them in this order, as [`../docs/INSTALL.md`](../docs/INSTALL.md) says:

| | |
|---|---|
| `preparar.ps1` | Downloads the game's code, puts our changes in it, and fetches the original game, the compiler, SDL2 and Mesa |
| `compilar.ps1` | Builds the game. If you change something, it only builds that again |
| `empaquetar.ps1 -Version 1.0.0.0` | Packages it and signs it with your certificate. With `-Semilla`, a minimal package, for a console that says there is no room |

These are the ones they use, and they are not run on their own:

| | |
|---|---|
| `comun.ps1` | What the other three share |
| `construir.py` | What `compilar.ps1` does: what is built, and with which options |
| `imagenes.ps1` | Draws the images that are missing from the package |

There is no path to edit: everything goes in the folder that contains this repository. Each step leaves everything it says in
`registros\`, next to it.

⚠ What you change by hand in `juego\` is lost when this recipe changes: `preparar.ps1` puts it back as it comes.

`-Version` has to go up with every package. The console will not replace an installed package with
another one carrying the same version, and the failure looks like the new build is broken.
