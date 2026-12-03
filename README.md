# Vinyl Brake (VST3, JUCE)

**Autor:** Devin Daniels · **Empresa:** Fl3x Code

Efecto tipo "disco de vinilo frenándose": **una sola perilla (STOP)** baja el pitch (varispeed) y cierra un filtro lowpass de 24 dB/oct al mismo tiempo. Al llegar al final aplica un fade suave para que el audio quede completamente detenido.

## Controles

- **STOP**: 0% = normal, 100% = disco detenido. Es la perilla principal.
- **Range**: cuánto baja el pitch al frenar (1 a 36 semitonos, en pasos enteros). Por defecto 24 st (2 octavas).
- **Filter**: frecuencia a la que llega el lowpass cuando STOP está al 100%.
- **RESO**: resonancia del filtro.
- **Smoothness**: tiempo de suavizado de la perilla STOP (evita clics y hace el frenado más musical).

## SKINS

La fila **SKINS** de la parte inferior cambia el color de acento del plugin (perillas, arco de valor, etiqueta del vinilo y marca de rotación). Opciones: naranja (por defecto), rojo, verde, azul, azul aquamarina, morado y blanco. El skin blanco también aclara la interfaz gris. La selección se guarda con el estado del plugin.

## Cómo funciona

- El audio pasa por un buffer circular con latencia base corta.
- La velocidad de lectura se reduce según STOP y Range (`rate = 2^(semitones/12)`), lo que baja el pitch y ralentiza la reproducción igual que un plato.
- Dos filtros TPT lowpass en serie (24 dB/oct) siguen a STOP: abierto en 0%, cerrado en Filter al 100%.
- Cerca del final de STOP se aplica un fade suave a silencio.
- Si la cabeza de lectura se retrasa demasiado, se resincroniza con un crossfade corto para evitar artefactos.

## Compilar (Windows, Visual Studio 2022)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

El VST3 queda en `build/VinylBrake_artefacts/Release/VST3/Vinyl Brake.vst3`. Copia la carpeta completa a `C:\Program Files\Common Files\VST3\`.

## Compilar con MinGW-w64 (w64devkit)

Si tienes w64devkit, usa su entorno y apunta CMake a un JUCE local si ya lo tienes:

```powershell
cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_JUCE="C:\ruta\a\JUCE-8.0.4"
cmake --build build-mingw --config Release
```

## Notas

- Es un efecto (audio in/out), no un instrumento. Inserta el VST3 en un canal de audio o bus de mezcla.
- Para automatizar el cierre tipo DJ, automatiza **STOP**.
- JUCE se descarga por FetchContent la primera vez (licencia de JUCE aplica por separado).
