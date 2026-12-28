# AutoMix Stage Studio (VST3 — Windows 64-bit / REAPER)

Posicionador Acústico Estéreo 2D y Channel Strip con estética **Púrpura y Azul Eléctrico Neón**, listo para compilar automáticamente en GitHub Actions y usar en **REAPER (Windows 10/11 64-bit)**.

## Características
- **Escenario Estéreo 2D interactivo**: arrastra el nodo para controlar Panorama (L/R) y Profundidad (Reverb) en tiempo real, con nodos fantasma de referencia del estilo seleccionado.
- **Channel Strip completo**: Panorama, Fader (-24 a +12 dB), Reverb Send (0–100%), Ecualizador de 3 bandas (Bajos 150 Hz, Medios 1.2 kHz, Agudos 6 kHz), Reset y Mute.
- **Auto-Posicionamiento y Referencia Rápida**: botón `AUTO` y accesos rápidos (`Voz`, `Gtr Solo`, `Gtr Rítm`, `Bajo`, `Kick`, `Percusión`) adaptados a 5 estilos musicales.
- **Medidores LED estéreo**: Entrada L/R (`IN`) y Salida Stage L/R (`OUT`).
- **12 Presets de fábrica** + botones `SAVE` y `LOAD` en formato `.xml`.

---

## Cómo compilarlo en GitHub (sin instalar nada en tu PC)

1. **Extrae** el archivo `AUTOMIX_STAGE_STUDIO_PROYECTO.zip`.
2. Entra a [GitHub](https://github.com) y crea un repositorio nuevo (por ejemplo: `AutoMix-Stage-Studio`).
3. Haz clic en **Add file → Upload files** y sube **todo el contenido** de la carpeta `AUTOMIX_STAGE_STUDIO/`.
   - **IMPORTANTE en Windows:** la carpeta `.github` puede estar oculta. En el Explorador de Windows activa **Ver → Mostrar → Elementos ocultos** para asegurarte de subir `.github/workflows/build-windows.yml`. Si no aparece, créalo manualmente en GitHub con esa ruta exacta.
4. Haz clic en **Commit changes**.
5. Ve a la pestaña **Actions** de tu repositorio. Verás ejecutarse el flujo **Build AutoMix Stage Studio (Windows x64 VST3)** (tarda ~4–6 minutos).
6. Cuando aparezca el **check verde**, entra al workflow y descarga el Artifact **`AutoMix-Stage-Studio-VST3-Windows-x64`**.
7. Descomprime el archivo descargado y copia **`AutoMix Stage Studio.vst3`** a:
   ```
   C:\Program Files\Common Files\VST3\
   ```
8. Abre **REAPER**, ve a `Options → Preferences → Plug-ins → VST` y haz clic en **Re-scan**.

---

## Compilación local opcional (Windows)
Si tienes Visual Studio 2022 y CMake instalados, ejecuta `compilar_windows.bat`.
