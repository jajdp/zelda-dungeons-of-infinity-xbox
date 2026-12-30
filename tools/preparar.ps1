# Trae el código del juego, el juego original y lo que hace falta para compilar, en las versiones con las que está probado, y le pone
# al código los cambios de esta receta. Se puede repetir: lo que ya está se queda como está, y si la receta ha cambiado, pone los
# cambios nuevos.
#
# ⚠ Lo que cambies a mano en juego\ se pierde cuando la receta cambia.
. (Join-Path $PSScriptRoot 'comun.ps1')
if (-not (Get-Command git -EA SilentlyContinue)) { throw 'Falta Git: https://git-scm.com/downloads/win' }
[void](Find-Python)
$env:GIT_TERMINAL_PROMPT = '0'             # si una dirección ya no existe, que falle en vez de pedir una contraseña
$descargas = Join-Path $raiz 'descargas'
$tar = "$env:SystemRoot\System32\tar.exe"  # el de Windows: el de Git no abre un .zip

# Un repositorio en un commit exacto, sin su historia y con los renglones tal como los publica su autor: el parche los necesita así.
function Get-Commit([string]$destino, [string]$url, [string]$commit) {
    if (-not (Test-Path -LiteralPath "$destino\.git")) { & git init -q $destino }
    & git -C $destino config core.autocrlf false
    & git -C $destino config core.eol lf
    & git -C $destino cat-file -e "$commit^{commit}"
    if ($LASTEXITCODE) { & git -C $destino fetch -q --depth 1 $url $commit }
    if ($LASTEXITCODE -eq 0) { & git -C $destino reset -q --hard $commit }
}

# Un archivo suelto, en descargas\. Si no es el que tiene que ser, no se usa.
function Get-Archivo([string]$paso, [string]$url, [string]$sha256) {
    $destino = Join-Path $descargas (Split-Path -Leaf $url)
    Invoke-Paso $paso {
        New-Item -ItemType Directory -Force $descargas | Out-Null
        if (-not (Test-Path -LiteralPath $destino)) {
            & curl.exe --fail -sSL -o "$destino.parte" $url
            if ($LASTEXITCODE -eq 0) { Move-Item -LiteralPath "$destino.parte" $destino }
        }
    }
    $es = (Get-FileHash -LiteralPath $destino -Algorithm SHA256).Hash
    if ($es -ne $sha256) { throw "$destino no es el archivo que se esperaba (SHA-256 $es): apártalo y repite." }
    $destino
}

# --- el código del juego, con el parche -------------------------------------------------------------------------------
$commit = 'e5ba464f1f2b7f5802b1841b13215bcfabd5b4fe'         # la versión 3.0.1
$parche = Join-Path $repo 'patches\01-xbox.patch'
$receta = "$commit $((Get-FileHash -LiteralPath $parche -Algorithm SHA256).Hash)"
$marca  = Join-Path $juego '.git\receta.txt'                 # lo que lleva puesto; se escribe lo último
if ((Test-Path -LiteralPath $marca) -and (Get-Content -LiteralPath $marca -Raw).Trim() -eq $receta) {
    Write-Host '== el juego ya estaba' -ForegroundColor Cyan
} else {
    Invoke-Paso 'preparar-1-juego' { Get-Commit $juego 'https://github.com/saschb2b/The-Legend-of-Zelda-Dungeons-of-Infinity-and-Beyond' $commit }
    Invoke-Paso 'preparar-2-parche' { & git -C $juego apply --whitespace=nowarn $parche }
    Set-Content -LiteralPath $marca -Value $receta -Encoding ascii
}

# --- el juego original, del que salen los dibujos y los sonidos -------------------------------------------------------
# En un PC, el propio juego lo baja de este mismo sitio la primera vez que se abre. En la consola va dentro del paquete.
if (Test-Path -LiteralPath "$original\zeldadoi.port") { Write-Host '== el original ya estaba' -ForegroundColor Cyan } else {
    $zip = Get-Archivo 'preparar-3-original' 'https://github.com/PortsMaster-MV/PortMaster-MV-New/releases/download/2024-12-03_1532/zeldadoi.zip' `
        'CF13009F3F8F5578A17CA4A45DE051EA1315280037F01434C187EBC9D9E91353'
    Invoke-Paso 'preparar-4-original' { & $tar -xf $zip -C $descargas 'zeldadoi/zeldadoi.port' }
    $es = (Get-FileHash -LiteralPath "$descargas\zeldadoi\zeldadoi.port" -Algorithm SHA256).Hash
    if ($es -ne 'DF37214A5B1DD7E91050A4DF686103ADE56B53C935792ADA0F96766C4413CADE') { throw "zeldadoi.port no es el que se esperaba (SHA-256 $es)." }
    New-Item -ItemType Directory -Force $original | Out-Null
    Move-Item -LiteralPath "$descargas\zeldadoi\zeldadoi.port" "$original\zeldadoi.port"
}

# --- las bibliotecas de la consola, ya compiladas --------------------------------------------------------------------
if (Test-Path -LiteralPath "$sdl\x64\bin\SDL2.dll") { Write-Host '== SDL2 ya estaba' -ForegroundColor Cyan } else {
    Invoke-Paso 'preparar-5-sdl2' { Get-Commit $sdl 'https://github.com/worleydl/uwp-dep' '0ec87d2406b47743772e2787654275a6f6c0e284' }
}
# Mesa 25.2.6, la única con la que se ha probado. Está en un commit que ya no cuelga de ninguna rama, y GitHub lo sirve mientras lo
# conserve.
if (Test-Path -LiteralPath "$mesa\x64\bin\opengl32.dll") { Write-Host '== Mesa ya estaba' -ForegroundColor Cyan } else {
    try {
        Invoke-Paso 'preparar-6-mesa' { Get-Commit $mesa 'https://github.com/XboxEmulationHub/uwp-dep' 'b794346c0ec3df6e6c785f9915cbc308bf1129a9' }
    } catch {
        Write-Warning ('No se ha podido bajar la Mesa 25.2.6, la única probada. Si hay conexión, es que GitHub ya no la conserva: el ' +
            'paquete llevará la 25.1.1 que viene con SDL2, y con esa no se ha probado este juego. Para intentarlo otra vez, repite este guion.')
    }
}

# --- con qué se compila ----------------------------------------------------------------------------------------------
if (Test-Path -LiteralPath $llvm) { Write-Host '== clang ya estaba' -ForegroundColor Cyan } else {
    $cual = 'llvm-mingw-20260616-ucrt-x86_64'
    $zip = Get-Archivo 'preparar-7-clang' "https://github.com/mstorsjo/llvm-mingw/releases/download/20260616/$cual.zip" `
        'B9B68A4D276E16FA25802AABA458E4638F64B3884C290AACCDC2D87083B6CA35'
    Invoke-Paso 'preparar-8-clang' { & $tar -xf $zip -C $descargas }
    Move-Item -LiteralPath "$descargas\$cual" $llvm
}

Write-Host "todo listo en $raiz. La carpeta «descargas» ya no hace falta." -ForegroundColor Green
