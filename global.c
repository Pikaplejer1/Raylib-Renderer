#include "global.h"
#include "mathD.h"

Color *framebuffer;
Texture2D tex;
float *zBuffer;
Vec3 cameraPos = {0,0,0};
Vec3 lightSource = {-0.5,-1, 1};
float ambient = 0.15f;
Vec3 toLight;

float ks=0.5;
float shininess=128;