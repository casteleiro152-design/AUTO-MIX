@echo off
echo ======================================================
echo  Compilando AutoMix Stage Studio v2 (VST3 Windows x64)
echo ======================================================
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 exit /b %errorlevel%
cmake --build build --config Release --target AutoMixStageStudio_VST3 --parallel
if %errorlevel% neq 0 exit /b %errorlevel%
echo.
echo Compilacion exitosa!
echo Archivo generado en: build\AutoMixStageStudio_artefacts\Release\VST3\AutoMix Stage Studio.vst3
pause
