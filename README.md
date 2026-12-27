# RandonX - Etapas 2 y 3 (motor y captura)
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
Con audio sonando: CAPTURE, esperar, STOP (máximo 8 s). Arrastrar sobre la onda para elegir un fragmento. PLAY lo repite en bucle: REVERSE invertido, STUTTERS con repeticiones al BPM. RESET detiene y selecciona todo. Rate actúa con SYNC apagado; la división, con SYNC encendido.

DRAG TO DAW: arrastrar el botón a una pista (se guarda una copia en Documentos/RandonX) o hacer clic para "Guardar como".

SLOTS: "+" elige un módulo (por ahora, Filtro). ON/OFF lo activa; el nombre abre su control y permite quitarlo. Se procesan del 1 al 4 y se guardan con el proyecto.

Pendiente: presets y guardar el audio capturado con el proyecto.
