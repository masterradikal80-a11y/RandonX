# RandonX - Etapa 1 (estructura e interfaz)
**Estado: sin compilar ni probar.**

## Compilar en Windows
Instalar Visual Studio 2022 ("Desarrollo para escritorio con C++"), CMake y Git. En esta carpeta:

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Sin instalar nada: subir la carpeta a un repositorio de GitHub y abrir Actions > Compilar VST3; el plugin queda en "Artifacts".

## Instalar
Copiar la carpeta RandonX.vst3 (de build/RandonX_artefacts/Release/VST3) a C:\Program Files\Common Files\VST3
- FL Studio: Options > Manage plugins > Find installed plugins.
- Ableton Live: Preferences > Plug-Ins > activar VST3 System Folders > Rescan.

## Probar
La interfaz escala; el interruptor, Rate, Depth, división y Sync se mueven, se automatizan y se guardan con el proyecto.
El audio pasa sin cambios. Capture, Play, Reset, Drag to DAW y slots todavía no funcionan.
