# Compilarlo e instalarlo

*(English: [INSTALL.md](INSTALL.md))*

De una carpeta vacía al juego en la consola. Se siguió así, con las órdenes de esta página, antes de publicarla. Los pasos 2, 3 y 5
tardan unos minutos, y casi todo ese rato es la descarga, de unos 340 MB. No hace falta ninguna ROM.

## 1. Lo que necesita el PC

| | |
|---|---|
| **Windows** | 10 u 11, de 64 bits, y unos 2 GB libres en la unidad donde se compila |
| **[Git](https://git-scm.com/downloads/win)** | Cualquier versión reciente |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 o más nuevo |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Basta el Community, que es gratis. En su instalador: la carga de trabajo **Desarrollo para el escritorio con C++** (*Desktop development with C++*) y, en **Componentes individuales**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), que su buscador encuentra por el nombre |

Si falta algo, los guiones se paran enseguida y dicen qué.

**Todas las órdenes de esta página van en el mismo sitio:**

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde la carpeta que se crea para esto, `C:\zdoi`.

## 2. Bajarlo todo

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Estas líneas crean la carpeta, `C:\zdoi`, y entran en ella.

```powershell
mkdir C:\zdoi
cd C:\zdoi
git clone https://github.com/jajdp/zelda-dungeons-of-infinity-xbox
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\preparar.ps1
```

La carpeta puede ser otra, siempre que su ruta sea corta y **no lleve espacios**.

`preparar.ps1` trae el código del juego y le pone nuestros cambios; baja de PortMaster el juego original, del que salen los dibujos y los
sonidos, que es lo mismo que hace el propio juego en un PC la primera vez que se abre; y baja con qué se compila: clang, y SDL2 y Mesa ya
compiladas para la consola.

**Ha ido bien si** termina con una línea verde, `todo listo en C:\zdoi`. Si se corta a medias, vuelve a ejecutarlo: lo que ya
está se queda como está.

## 3. Compilar el juego

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\zdoi` (escribe antes `cd C:\zdoi`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\compilar.ps1
```

Son unos 850 archivos: un par de minutos en un PC de muchos núcleos, y bastante más en uno modesto.

**Ha ido bien si** la última línea empieza por `listo: C:\zdoi\compilado\beyond.exe`.

## 4. El certificado

Una consola solo instala paquetes firmados, y la firma es tuya. **Una vez y nunca más**, crea un certificado:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde cualquier carpeta.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

Se queda en tu usuario de Windows, y la consola no necesita una copia. Si ya hiciste uno para otro juego, vale el mismo.

## 5. El paquete

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\zdoi` (escribe antes `cd C:\zdoi`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**Ha ido bien si** termina con `listo: C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_1.0.0.0_x64.msix`. Al lado deja
`Microsoft.VCLibs.x64.14.00.appx`, las bibliotecas de C++ de Microsoft, que la consola pide. Si ya tenías otros certificados tuyos,
se para y los enumera: elige uno con `-Certificado 'CN=My Xbox packages'`.

⚠ Ese paquete lleva dentro el juego original, con dibujos y sonidos que tienen dueño: es para tus consolas, no para compartirlo.

El paquete sale con unas imágenes sencillas: el signo del infinito sobre un fondo azul. Para poner las tuyas, mira
[ASSETS.es.md](ASSETS.es.md).

## 6. Instalarlo

La consola tiene que estar en **modo desarrollador** ([cómo se activa](https://learn.microsoft.com/es-es/windows/uwp/xbox-apps/devkit-activation)),
**con un perfil iniciado** y con su portal encendido: en **Dev Home**, pestaña **Home**, **Remote Access Settings**, marca
**Enable Xbox Device Portal** y pon un usuario y una contraseña. La dirección la enseña ahí el propio Dev Home.

1. En el PC, abre esa dirección en un navegador: `https://`, los números de la consola y `:11443` al final. El navegador avisa de
   que el sitio no es de confianza, porque el certificado es de la propia consola: sigue adelante y escribe ese usuario y esa
   contraseña.
2. En **Home**, dentro de **My games & apps**, pulsa **Add**.
3. Elige `C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_1.0.0.0_x64.msix` y pulsa **Next**.
4. Como dependencia, elige `C:\zdoi\paquetes\Microsoft.VCLibs.x64.14.00.appx`, y pulsa **Start**.

**Ha ido bien si** **Zelda: Dungeons of Infinity and Beyond** aparece en esa lista. Si la consola dice que no hay sitio, mira
[ese apartado](#si-la-consola-dice-que-no-hay-sitio).

## 7. Jugar

**La primera vez se para a ratos.** La consola tiene que preparar los sombreadores del juego, que son enormes, y la imagen se queda quieta
mientras sale uno nuevo. Al entrar en el castillo son unos dos segundos en una Series S, y hasta veinte en una Series X. Los apunta, y desde
la vez siguiente los prepara todos al abrirlo, mientras se ve «Loading» —unos 7 segundos en una Series S y 12 en una Series X—, y ya no se
para ([cómo](HOW-IT-WORKS.es.md#los-sombreadores-hechos-otra-vez-en-cada-arranque)).

**Y va directo al bosque.** Mientras nadie haya jugado ni cambiado nada, pulsar un botón en la portada empieza una aventura. El menú, con las
opciones, sale al terminarla o al dejarla.

| Qué | Mando de Xbox | Teclado USB |
|---|---|---|
| Andar | La palanca izquierda o la cruceta | `W` `A` `S` `D` o las flechas |
| Hablar, abrir, levantar | **A** | `K` o `Alt` |
| Espada | **B** | `J` o `Ctrl` |
| Usar el objeto | **X** | `L` o `Z` |
| Mapa | **Y** | `M` |
| Andar de lado, sin girarse | **RT** | `Mayús` |
| Inventario | **Menú** | `Intro` o `I` |
| Pausa | **Ver** | `Esc` |
| Enseñar u ocultar el estado | Pulsar la palanca derecha | `Tab` o `F1` |

- **El idioma** es el de la consola, si el juego lo tiene —español, inglés, francés, alemán o portugués de Brasil—, y se cambia en
  **Opciones**.
- **Cuántas imágenes por segundo** se ve arriba a la izquierda. Se quita en **Opciones** → **Pantalla** → **Ver FPS**.
- **Guardar:** en las tiendas de campamento. Al bajar a un piso nuevo se guarda solo. ⚠ Al morir, la aventura se acaba.
- **Salir con el botón Xbox:** la consola cierra el juego al rato, que es lo que hace el modo desarrollador. Al abrirlo otra vez,
  **Continuar** te devuelve al principio del piso en el que estabas, o a tu último campamento.
- **Hasta cuatro jugadores en la misma pantalla:** con la aventura empezada, **Menú** en otro mando. Por internet no se puede: aquí el juego
  no se conecta a nada.

## 8. Actualizarlo o quitarlo

**Un paquete nuevo**, con otras imágenes o porque esta receta ha cambiado: `git -C zelda-dungeons-of-infinity-xbox pull`, y después otra
vez los pasos 2 (solo su última línea), 3 y 5, subiendo la versión cada vez: la consola no admite un paquete distinto con el mismo
número, ni uno más bajo. Cierra el juego e instálalo encima, como en el paso 6: las partidas y los ajustes se quedan.

**Quitarlo de la consola**: en Dev Home, sobre el juego, el botón **Ver** y **Uninstall**. ⚠ Se lleva **tus partidas**: están en
`LocalState\savedata`, y el **File explorer** del portal deja bajarlas antes, archivo por archivo: **LocalAppData** → la carpeta que empieza
por `ZeldaDungeonsOfInfinity` → `LocalState`.

**Del PC**: borra `C:\zdoi`. Y el certificado, si no lo quieres para nada más: en `certmgr.msc`, dentro de **Personal**, y la
copia que Windows deja en **Entidades de certificación intermedias**.

## Si la consola dice que no hay sitio

La primera instalación de un programa pasa por una zona de la consola de solo 5 GB, que comparten todos los que instales. Si está casi
llena contesta `There is not enough space on the disk` (`0x80070070`), aunque quede sitio de sobra en el resto. Las actualizaciones
van a otro lado. Así que se instala primero un paquete mínimo, la **semilla**, y después el de verdad, que ya es una actualización:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\zdoi` (escribe antes `cd C:\zdoi`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-dungeons-of-infinity-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Instala `C:\zdoi\paquetes\ZeldaDungeonsOfInfinity_0.9.0.0_x64-semilla.msix` como en el paso 6, no lo abras, y repite el paso 6 con el
paquete de verdad.

## Cuando algo sale mal

| Lo que ves | Lo que es |
|---|---|
| `A Visual Studio 2022 le falta: …` | Ese componente no está instalado: añádelo con el instalador de Visual Studio |
| `Falta Python 3.10 o más nuevo` | No hay Python, o es viejo. Un Windows nuevo trae un `python` que solo abre la Tienda: ese no vale |
| `La carpeta … lleva espacios` | Usa otra carpeta, como `C:\zdoi` |
| Falla un paso que empieza por `preparar-` | No hay conexión, o se ha cortado. Vuelve a ejecutarlo |
| `… no es el archivo que se esperaba` | La descarga llegó mal: aparta ese archivo de `descargas\` y vuelve a ejecutar `preparar.ps1` |
| La consola rechaza el paquete, o lo instala y sigue siendo el de antes | La versión no ha subido: el paso 5 con un `-Version` más alto |
| El juego está instalado, y al abrirlo no hace nada | No hay ningún perfil iniciado en la consola: pasa después de cada reinicio |
| Una sala se ve muy oscura | Es así: hay salas sin luz. La lámpara, o **Opciones** → **Accesibilidad** → **Luz en salas oscuras** |
| Se ve plano, sin relieve | La vista 3D está apagada: **Opciones** → **Pantalla** → **Vista HD-2D** |

Lo que el juego cuenta de sí mismo está en `LocalState\arranque.txt` y `LocalState\log.txt`; lo de la vez anterior, en
`arranque-anterior.txt` y `log-before.txt`.
