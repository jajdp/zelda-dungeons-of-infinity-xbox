# Dibuja las imágenes que falten en el paquete: los mosaicos y la pantalla de carga. Las que ya estén se quedan como están. No se
# ejecuta solo: lo llama empaquetar.ps1.
param([Parameter(Mandatory)][string]$Paquete)
. (Join-Path $PSScriptRoot 'comun.ps1')
Add-Type -AssemblyName System.Drawing
$fondo = [Drawing.Color]::FromArgb(16, 22, 48)
$oro   = [Drawing.Color]::FromArgb(236, 200, 96)

# Al doble de lo que dice su nombre: en un televisor de 4K, la consola las enseña a ese tamaño.
$tamanos = [ordered]@{
    'StoreLogo.png' = 100, 100; 'Square44x44Logo.png' = 88, 88; 'Square71x71Logo.png' = 142, 142
    'Square150x150Logo.png' = 300, 300; 'Square310x310Logo.png' = 620, 620; 'Wide310x150Logo.png' = 620, 300
    'SplashScreen.png' = 1240, 600
}
foreach ($cual in $tamanos.Keys) {
    $ruta = "$Paquete\Mosaicos\$cual"
    if (Test-Path -LiteralPath $ruta) { "ya estaba: $ruta"; continue }
    $ancho, $alto = $tamanos[$cual]
    $imagen = New-Object Drawing.Bitmap $ancho, $alto
    $lapiz = [Drawing.Graphics]::FromImage($imagen)
    $lapiz.TextRenderingHint = 'AntiAliasGridFit'
    $lapiz.Clear($fondo)
    $letra = New-Object Drawing.Font 'Segoe UI', ([single]($alto * 0.62)), 'Bold', 'Pixel'
    $tinta = New-Object Drawing.SolidBrush $oro
    $centro = New-Object Drawing.StringFormat
    $centro.Alignment = 'Center'; $centro.LineAlignment = 'Center'
    $lapiz.DrawString([string][char]0x221E, $letra, $tinta, [single]($ancho / 2), [single]($alto / 2), $centro)
    $imagen.Save($ruta, [Drawing.Imaging.ImageFormat]::Png)
    $letra, $tinta, $centro, $lapiz, $imagen | ForEach-Object { $_.Dispose() }
    "dibujada: $ruta"
}

# El color que más se repite en el borde de arriba de la pantalla de carga: empaquetar.ps1 lo pone alrededor.
$carga = [Drawing.Bitmap]::FromFile("$Paquete\Mosaicos\SplashScreen.png")
$borde = foreach ($i in 0..($carga.Width - 1)) { $punto = $carga.GetPixel($i, 0); '#{0:X2}{1:X2}{2:X2}' -f $punto.R, $punto.G, $punto.B }
$carga.Dispose()
$color = ($borde | Group-Object | Sort-Object Count -Descending | Select-Object -First 1).Name
Set-Content -LiteralPath "$registros\color-de-la-carga.txt" -Value $color -Encoding ascii -NoNewline
"alrededor de la pantalla de carga: $color"
