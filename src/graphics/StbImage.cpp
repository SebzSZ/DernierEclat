// Genera la implementación de stb_image en una única unidad de compilación.
// Solo se habilitan PNG, JPEG y TGA (cubemap provisional).
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_TGA
#include <stb_image.h>
