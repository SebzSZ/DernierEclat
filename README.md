# Dernier Éclat

Videojuego 3D de suspenso y exploración desarrollado con C++17 y OpenGL 3.3 Core. El jugador debe recorrer un laberinto, reunir cuatro fragmentos y evitar que el enemigo lo alcance.

El proyecto incluye menú introductorio, escena jugable, sistema de persecución con navegación A*, linterna, cofres reales y señuelos, audio, animaciones, colisiones, terreno, niebla, skybox y sombras.

## Requisitos

- CMake 3.22 o posterior.
- Compilador compatible con C++17.
- Controlador compatible con OpenGL 3.3 Core.
- Conexión a internet durante la primera configuración para descargar GLFW, GLM y Assimp.

CMake obtiene las dependencias GLFW, GLM y Assimp mediante `FetchContent`. FreeType y OpenAL Soft utilizan los archivos incluidos en `third_party/`.

## Compilación

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Para ejecutarlo:

```powershell
.\build\DernierEclat.exe
```

## Objetivo

El objetivo comienza con cuatro cofres reales y cuatro señuelos repartidos por el laberinto.

1. Localiza los cofres.
2. Abre los cuatro cofres reales.
3. Evita los señuelos y al enemigo.
4. Cuando obtengas los cuatro fragmentos, el bloqueo de entrada desaparecerá.
5. Alcanza el arco de salida para ganar.

## Autor

**Sebastián B. López** · [@SebzSZ](https://github.com/SebzSZ)
