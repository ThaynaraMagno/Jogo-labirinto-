// textures.h - carregamento/geracao de texturas
#ifndef TEXTURES_H
#define TEXTURES_H
#include "game.h"
// kind (so p/ fallback procedural): 0 tijolo, 1 piso pedra, 2 teto pedra,
// 3 painel metalico, 4 piso metalico, 5 teto metalico, 6 sebe, 7 grama
GLuint loadTexture(const char *file, int kind);
GLuint makeGlowTexture();
bool exportProceduralBMP(int kind, const char *file);   // --export-textures     // gradiente radial usado nos halos de luz
#endif
