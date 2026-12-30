# -*- coding: utf-8 -*-
"""Compila el juego para la consola: con clang y el ABI de Visual C++, y enlazado con ld.lld.

Lo lanza compilar.ps1, que antes carga el entorno «store» de Visual Studio: sin él, INCLUDE y LIB apuntarían a las bibliotecas de
escritorio, y el programa no valdría para la consola.

Genera lo mismo que el CMake del proyecto (los guiones del juego pasados a C++, los textos y los añadidos), con sus propias
herramientas, y compila los mismos archivos, menos los que hablan con partes de Windows que la consola no tiene: src/sistema.cpp
pone lo mínimo en su lugar. Es clang porque el código es para GCC, y la consola exige el ABI de Visual C++. Un archivo se vuelve a
compilar si cambian él, alguna de las cabeceras que usa o las opciones.
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

_op = argparse.ArgumentParser(description="Compila el juego para la consola. Lo lanza compilar.ps1.")
_op.add_argument("--juego", type=Path, required=True, help="el código del juego, con el parche puesto")
_op.add_argument("--llvm", type=Path, required=True, help="llvm-mingw, con clang 22")
_op.add_argument("--sdl", type=Path, required=True, help="SDL2 compilada para la consola")
_op.add_argument("--sale", type=Path, required=True, help="donde se deja el programa")
_op.add_argument("--version", required=True, help="la del juego, que él mismo enseña")
A = _op.parse_args()

JUEGO, SALE, OBJ, HECHO = A.juego.resolve(), A.sale.resolve(), A.sale.resolve() / "obj", A.sale.resolve() / "guiones"
MOTOR, GUIONES = JUEGO / "engine", JUEGO / "game"
FUENTES = Path(__file__).resolve().parent.parent / "src"
CLANG, CLANGXX, LLD = (str(A.llvm / "bin" / f"{n}.exe") for n in ("clang", "clang++", "ld.lld"))
TARGET = "--target=x86_64-pc-windows-msvc"

CARPETAS = ["core", "language", "data", "script", "sound", "draw", "net", "system", "world", "view", "library", "app"]
# Las pantallas con HDR, por Direct3D, y las descargas, por WinHTTP: la consola no tiene ni una cosa ni la otra
FUERA = {"system/hdr_windows.cpp", "system/hdr_display_windows.cpp", "system/hdr_way.cpp", "system/download_windows.cpp"}
CON_SDL = ("system/", "app/", "main.cpp")                       # donde src/uwp.h cambia cuatro funciones de SDL por las nuestras

INCLUYE = ["-I", MOTOR, "-I", HECHO, "-isystem", A.sdl / "include" / "SDL2", "-isystem", A.sdl / "include"]
DEL_JUEGO = [TARGET, "-O3", "-DNDEBUG", "-ffp-contract=off", "-D_MT", "-D_DLL",         # el CRT de Visual C++ en una DLL
             "-D_USE_MATH_DEFINES", "-D_CRT_SECURE_NO_WARNINGS", "-D_CRT_NONSTDC_NO_WARNINGS", "-DNOMINMAX",
             "-D__PRFCHWINTRIN_H",                              # SDL2 y clang declaran la misma función: basta con la de clang
             "-DWIN32_LEAN_AND_MEAN",                           # windows.h entero llama «small» a char
             "-Wno-c++11-narrowing", "-w"]
DE_CPP = ["-std=gnu++17", "-fno-exceptions", "-fno-rtti", "-D_HAS_EXCEPTIONS=0"]
# Lo nuestro. WINAPI_FAMILY_APP, porque sin ella SDL no declara SDL_WinRTRunApp; C++20, porque C++/WinRT pide <coroutine>
NUESTRO = [TARGET, "-std=c++20", "-O2", "-D_MT", "-D_DLL", "-DWINAPI_FAMILY=WINAPI_FAMILY_APP", "-D__PRFCHWINTRIN_H", "-w", "-I", FUENTES]
BIBLIOTECAS = ["SDL2.lib", "WindowsApp.lib", "OneCore.lib", "ntdll.lib", "msvcrt.lib", "msvcprt.lib", "vcruntime.lib", "ucrt.lib"]


def corre(orden, **mas):
    r = subprocess.run([str(o) for o in orden], capture_output=True, text=True, encoding="utf-8", errors="replace", **mas)
    return r.returncode, r.stdout + r.stderr


def genera():
    """Los añadidos, los textos y los guiones en C++. Otra vez, solo si cambia el código del juego."""
    nuevo = max(f.stat().st_mtime for d in (GUIONES, MOTOR / "compiler", MOTOR / "tools") for f in d.rglob("*") if f.is_file())
    hecho = HECHO / "hecho.txt"
    if hecho.exists() and hecho.stat().st_mtime > nuevo:
        return
    HECHO.mkdir(parents=True, exist_ok=True)
    e = dict(os.environ, PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1")
    for orden in ([MOTOR / "tools" / "additions.py", GUIONES, SALE / "beyond.pack"],
                  [MOTOR / "compiler" / "texts.py", GUIONES / "text" / "en", HECHO],
                  [MOTOR / "compiler" / "compile.py", "--scripts", GUIONES, "--names", GUIONES / "names.json",
                   "--texts", HECHO / "texts.json", "--out", HECHO, "--additions", GUIONES / "additions.txt"]):
        codigo, dice = corre([sys.executable, *orden], env=e)
        print(dice)
        if codigo:
            sys.exit(f"error: {orden[0].name}")
    hecho.write_text("")


def vigente(objeto, usa):
    """¿El objeto es más nuevo que todo lo que clang leyó para hacerlo?"""
    if not (objeto.exists() and usa.exists()):
        return False
    leidos = re.split(r"(?<!\\)\s+", usa.read_text(encoding="utf-8", errors="replace").replace("\\\n", " ").split(": ", 1)[1].strip())
    cuando = objeto.stat().st_mtime
    leidos = [Path(l.replace("\\ ", " ")) for l in leidos]
    return all(l.exists() and l.stat().st_mtime <= cuando for l in leidos)


def compila(trabajo):
    orden, fuente, objeto = trabajo
    usa = objeto.with_suffix(".d")
    if vigente(objeto, usa):
        return fuente.name, 0, "", False
    return (fuente.name, *corre([*orden, "-MMD", "-MF", usa, "-c", fuente, "-o", objeto]), True)


def enlaza(objetos, exe, *mas):
    # Con la versión en /subsystem: ld.lld pone la 6.0, y a una aplicación con menos de la 6.2 la consola no la abre (0x8027025B)
    respuesta = OBJ / f"{exe.stem}.rsp"
    respuesta.write_text("\n".join(f'"{o}"' for o in objetos), encoding="utf-8")
    codigo, dice = corre([LLD, "-flavor", "link", "/nologo", "/machine:x64", "/subsystem:windows,10.0", "/appcontainer", "/dynamicbase",
                          "/nxcompat", *mas, f"/out:{exe}", f"@{respuesta}"])
    print(dice)
    if codigo:
        sys.exit(f"error: {exe.name} no enlaza")
    print(f"{exe}: {exe.stat().st_size:,} bytes")


def main():
    if os.environ.get("VSCMD_ARG_app_plat") != "UWP":
        sys.exit("error: falta el entorno «store» de Visual Studio: esto lo lanza compilar.ps1")
    OBJ.mkdir(parents=True, exist_ok=True)
    genera()
    del_motor = [f for c in CARPETAS for f in sorted((MOTOR / c).glob("*.cpp")) if f"{c}/{f.name}" not in FUERA]
    del_motor += [MOTOR / "compiler/direct.cpp", MOTOR / "third_party/stb_vorbis.c", MOTOR / "main.cpp"]
    propias = {"app/own_pack.cpp": [f'-DBEYOND_PACK="{(SALE / "beyond.pack").as_posix()}"'], "app/version.cpp": [f'-DBEYOND_VERSION="{A.version}"'],
               "main.cpp": ["-DBEYOND_SCRIPTS", "-DSDL_MAIN_HANDLED"], "third_party/stb_vorbis.c": ["-DSTB_VORBIS_NO_COMMENTS"]}
    trabajos = []

    def pon(orden, fuente, nombre):
        marca = hashlib.sha256(" ".join(str(o) for o in orden).encode()).hexdigest()[:8]
        trabajos.append((orden, fuente, OBJ / f"{nombre}.{marca}.obj"))

    for f in del_motor + sorted(HECHO.glob("*.cpp")):
        suyo = f.relative_to(MOTOR).as_posix() if f.is_relative_to(MOTOR) else "guiones/" + f.name
        extra = propias.get(suyo, []) + (["-include", FUENTES / "uwp.h"] if suyo.startswith(CON_SDL) else [])
        lenguaje = [CLANG] if f.suffix == ".c" else [CLANGXX, *DE_CPP]
        pon([*lenguaje, *DEL_JUEGO, *extra, *INCLUYE], f, suyo.replace("/", "_"))
    pon([CLANGXX, *DE_CPP, *DEL_JUEGO, *INCLUYE], FUENTES / "sistema.cpp", "uwp_sistema.cpp")
    for nombre in ("main.cpp", "recetas.cpp"):
        pon([CLANGXX, *NUESTRO, *INCLUYE], FUENTES / nombre, f"uwp_{nombre}")

    with ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
        hechos = list(hilos.map(compila, trabajos))
    mal = [h for h in hechos if h[1]]
    for nombre, _, dice, _ in mal[:20]:
        print(f"\n--- {nombre}\n{dice}")
    if mal:
        sys.exit(f"error: {len(mal)} archivos no compilan")
    print(f"{sum(h[3] for h in hechos)} de {len(hechos)} archivos compilados")
    enlaza([t[2] for t in trabajos] + BIBLIOTECAS, SALE / "beyond.exe", "/largeaddressaware", "/opt:ref", "/opt:icf", "/stack:8388608",
           "/nodefaultlib:libcmt", "/nodefaultlib:libcpmt", "/nodefaultlib:libvcruntime", "/nodefaultlib:libucrt",
           f"/libpath:{A.sdl / 'lib'}", f"/map:{SALE / 'beyond.map'}")

    # El programa del paquete mínimo, que solo hace falta si la consola dice que no hay sitio (docs\INSTALL)
    codigo, dice = corre([CLANG, TARGET, "-O1", "-c", FUENTES / "semilla.c", "-o", OBJ / "semilla.obj"])
    if codigo:
        sys.exit(f"error: semilla.c\n{dice}")
    enlaza([OBJ / "semilla.obj"], SALE / "semilla.exe", "/nodefaultlib", "/entry:wWinMain")


main()
