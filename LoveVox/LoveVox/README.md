# LOVE VOX – Professional Vocal Processor (v0.1)

Plugin VST3 solo para Windows 10/11 x64. C++17, JUCE 8.0.4, CMake.

## Obtener el .vst3

**En tu PC:** instala Visual Studio 2022 ("Desarrollo para el escritorio con C++"), CMake y Git.
Ejecuta `COMPILAR.bat` (la primera vez descarga JUCE y necesita Internet).

**En GitHub:** sube todo el contenido de esta carpeta (incluida `.github`) a un repositorio.
En la pestaña *Actions* se compila solo y podrás descargar `LOVE-VOX-VST3-Windows-x64`.

Instala copiando la carpeta `LOVE VOX.vst3` en `C:\Program Files\Common Files\VST3`.

## Estado

Comprobado con las pruebas automáticas en Linux (compilación de desarrollo):
200 presets, bypass, mix, módulos, 44.1–192 kHz, guardar/importar/exportar y estado del proyecto.

**Sin comprobar:** compilación con Visual Studio y uso dentro de FL Studio, Cubase, Studio One y Reaper.

## Cómo se usa
- Perilla grande: cantidad de la cadena vocal (filtro, EQ, de-esser, compresor, saturación, presencia, brillo, cuerpo).
- Vortex: chorus/flanger en movimiento. Ráfaga: stutter al tempo. 777: doblador ancho. Demon: voz grave distorsionada.
- Reverb / Delay: el primer clic muestra sus controles, otro clic activa o desactiva.
- Doble clic en una perilla: valor por defecto.
- Presets propios y favoritos: `%APPDATA%\LoveVox`.

## Pendiente / límites
- No incluye corrección de tono (autotune). La categoría "Voces con Autotune" está pensada para usarse después de un afinador.
- Los presets se generan a partir de 20 ajustes base y 10 variaciones; conviene revisarlos de oído.
- Para vender el plugin, revisa la licencia de JUCE.
