// entities.h - Bezier (camera), guardas, chaves, saida, lampadas, halos e ceu
#ifndef ENTITIES_H
#define ENTITIES_H
#include "game.h"
V3   bezier(V3 p0, V3 p1, V3 p2, V3 p3, float t);   // [P06]
void updateGuard(Guard &g, float dt);                // IA simples
void drawGuard(const Guard &g);                      // [P02] hierarquia
void drawKeys();
void drawExit();
void drawLamps();     // suportes/chamas/tubos de neon (geometria emissiva)
void drawGlows();     // halos aditivos (billboards) das luzes, chaves, olhos
void drawSky();       // fase 3: estrelas + lua (chamar com modelview so de rotacao)
#endif
