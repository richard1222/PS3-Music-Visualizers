/* stb_image implementation TU (v1.21): JPEG + PNG only, stdio
 * loading kept (cover art is decoded from file paths). Mirrors
 * the configuration BrewStore v1.02 proved on this stack. */
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_FAILURE_STRINGS
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
