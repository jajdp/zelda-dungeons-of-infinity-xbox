# tools/

*(English: [README.md](README.md))*

Se ejecutan en este orden, como dice [`../docs/INSTALL.es.md`](../docs/INSTALL.es.md):

| | |
|---|---|
| `preparar.ps1` | Descarga el código del juego, le pone nuestros cambios, y baja el juego original, el compilador, SDL2 y Mesa |
| `compilar.ps1` | Compila el juego. Si cambias algo, solo vuelve a compilar eso |
| `empaquetar.ps1 -Version 1.0.0.0` | Lo empaqueta y lo firma con tu certificado. Con `-Semilla`, un paquete mínimo, para cuando la consola dice que no hay sitio |

Estos son los que usan ellos, y no se ejecutan solos:

| | |
|---|---|
| `comun.ps1` | Lo que comparten los otros tres |
| `construir.py` | Lo que hace `compilar.ps1`: qué se compila y con qué opciones |
| `imagenes.ps1` | Dibuja las imágenes que falten en el paquete |

No hay ninguna ruta que editar: todo va en la carpeta que contiene a este repositorio. Cada paso deja todo lo que dice en
`registros\`, al lado.

⚠ Lo que cambies a mano en `juego\` se pierde cuando cambia esta receta: `preparar.ps1` lo deja otra vez como viene.

`-Version` tiene que subir en cada paquete. La consola no cambia un paquete instalado por otro que lleve la misma versión, y el fallo
hace pensar que lo que está mal es la compilación nueva.
