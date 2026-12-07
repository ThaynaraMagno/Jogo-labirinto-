// levels.h - lampadas/tochas de cada fase
#ifndef LEVELS_H
#define LEVELS_H
#include "game.h"
void placeLamps();            // distribui as fontes de luz pelo labirinto
void updateLamps(float t);    // anima intensidade/posicao (tremer, piscar, girar)
#endif
