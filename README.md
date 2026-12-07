# Dernier Éclat

Videojuego desarrollado como proyecto final de la materia Computación Gráfica Avanzada, durante el semestre 2027-1. Hecho con C++17 y OpenGL 3.3.

## Tecnologías y requisitos

- CMake 3.22 o posterior.
- Compilador de C y C++ con soporte para C++17.
- GPU/controlador compatible con OpenGL 3.3 Core.

## Cómo compilar y ejecutar

Abrir PowerShell en la carpeta del proyecto y ejecutar estos comandos para configurar y compilarlo:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Al terminar la compilación, iniciar el juego con el ejecutable generado:

```powershell
.\build\DernierEclat.exe
```

## Estructura

```text
.
├── assets/
│   ├── shaders/       # Shaders GLSL de iluminación, sombras y color sin iluminación
│   └── textures/      # Texturas de ejemplo
├── include/
│   ├── components/    # Cámara, luz, material y renderizador de malla
│   ├── core/          # Aplicación, ventana, entrada, rutas y consola
│   ├── graphics/      # Mallas, primitivas, texturas, shaders y renderizador
│   ├── scene/         # Escenas, objetos, componentes, transformaciones y registros
│   ├── glad/          # Cargador OpenGL incluido
│   ├── KHR/
│   └── stb/           # Decodificador de imágenes incluido
├── src/               # Implementaciones y comportamientos registrados
├── test/
│   ├── LightScene.cpp   # Registra LightingScene
│   ├── ModelScene.cpp   # Modelos, materiales y animación
│   └── ModelLight.cpp   # Registra ModelLightScene, cargada al iniciar
├── CMakeLists.txt
└── README.md
```

## Autor

**Sebastián B. López** · [@SebzSZ](https://github.com/SebzSZ)
