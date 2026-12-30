# Compila el juego para la consola: compilado\beyond.exe
# Se puede repetir las veces que haga falta. Solo vuelve a compilar lo que haya cambiado.
. (Join-Path $PSScriptRoot 'comun.ps1')
Confirm-Ruta "$juego\.git\receta.txt" 'Falta el código del juego: ejecuta preparar.ps1.'
Confirm-Ruta "$sdl\x64\lib\SDL2.lib" 'Falta SDL2: ejecuta preparar.ps1.'
Confirm-Ruta "$llvm\bin\clang.exe" 'Falta clang: ejecuta preparar.ps1.'
$python = Find-Python
Import-VisualStudio
Invoke-Paso 'compilar' {
    & $python -X utf8 (Join-Path $PSScriptRoot 'construir.py') --juego $juego --llvm $llvm --sdl "$sdl\x64" --sale $compilado --version 3.0.1
}
Confirm-Ruta $programa 'La compilación no ha dejado el programa.'
Write-Host ('listo: {0}  ({1:N1} MB)' -f $programa, ((Get-Item -LiteralPath $programa).Length / 1MB)) -ForegroundColor Green
