// The one place where stb_image is compiled: PNG and JPEG are all the demos load.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>
