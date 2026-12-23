@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto :error
cmake --build build --config Release --parallel || goto :error
echo.
echo LISTO. Copia la carpeta "LOVE VOX.vst3" que esta en build\LoveVox_artefacts\Release\VST3
echo a C:\Program Files\Common Files\VST3
pause
exit /b 0
:error
echo La compilacion fallo. Copia el texto del error.
pause
exit /b 1
