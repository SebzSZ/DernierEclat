#pragma once

#include "graphics/Mesh.h"

// ==============================
// Selección de primitivas
// ==============================
enum class PrimitiveType { Cube, Sphere, Plane };

class Primitives {
public:
    static MeshData create(PrimitiveType type, unsigned slices = 32, unsigned stacks = 16);
};