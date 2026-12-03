// Genera la implementación de stb_image en una única unidad de compilación.
// Solo se habilitan PNG y JPEG.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>
