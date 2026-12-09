# Dernier Éclat

Proyecto final de Computación Gráfica Avanzada (2027-1), desarrollado en C++17 y OpenGL 3.3.

## Compilación

Requiere CMake 3.22 o posterior, compilador C/C++ compatible con C++17 y un controlador OpenGL 3.3 Core. GLFW, GLM y Assimp se obtienen mediante FetchContent; FreeType y OpenAL Soft se compilan desde los archivos incluidos en `third_party/`.

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
.\build\DernierEclat.exe
```

Con un generador multiconfiguración, el ejecutable puede encontrarse en `build/Release/`. Los recursos y la DLL de OpenAL (Windows) se copian junto al ejecutable durante la compilación.

## Estructura

- `include/`: cabeceras propias del motor y del juego, agrupadas por sistema.
- `src/`: implementaciones con la misma organización; `scripts/` contiene behaviors registrados reutilizables.
- `src/game/`: cuatro escenas del juego y su HUD.
- `third_party/`: GLAD, stb_image y archivos fuente de FreeType y OpenAL Soft.
- `assets/`: recursos del videojuego; `shaders/` contiene los programas GLSL.
- `cmake/`: sincronización incremental de recursos.

## Escenas

`MainMenuScene` es el punto de entrada. ENTER avanza por la introducción y entra a `GameScene`. `GameScene` contiene una cámara libre, una luz direccional y el HUD; no contiene modelos, terreno, cielo ni mecánicas de juego. `VictoryScene` y `DefeatScene` conservan R para empezar una partida nueva. ESC cierra la aplicación y F12 alterna los colliders.

También se puede iniciar una escena por nombre:

```powershell
.\build\DernierEclat.exe GameScene
```

Las rutas de los recursos de interfaz y fuente se encuentran en `include/game/GameAssets.h`. Deben existir en `assets/` antes de ejecutar. El terreno, Skybox, audio, modelos y colisiones siguen disponibles como APIs del motor.

## Autor

**Sebastián B. López** · [@SebzSZ](https://github.com/SebzSZ)
