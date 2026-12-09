#pragma once

#include "graphics/Mesh.h"

enum class PrimitiveType { Cube, Sphere, Plane };

class Primitives {
public:
    // Cubo de lado uno, esfera de diámetro uno y plano XZ de lado uno con normal +Y.
    // Slices y stacks solo afectan a la esfera.
    static MeshData create(PrimitiveType type, unsigned slices = 32, unsigned stacks = 16);
};
