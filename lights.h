// lights.h - iluminacao (lanterna, luzes da fase, luz da saida, neblina)
#ifndef LIGHTS_H
#define LIGHTS_H
#include "game.h"
void setupFlashlight(bool intro);               // ANTES do gluLookAt (luz presa a camera)
void setupWorldLights(bool intro, float fade);  // DEPOIS do gluLookAt (luzes do mundo)
void setupRenderState(bool intro);              // materiais, shade model, texenv, neblina
#endif
