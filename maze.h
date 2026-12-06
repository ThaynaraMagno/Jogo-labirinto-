// maze.h - labirinto: geracao, itens, colisao e geometria das paredes
#ifndef MAZE_MODULE_H
#define MAZE_MODULE_H
#include "game.h"

bool  isWall(int x, int z);
float frand();
void  generateMaze();                   // DFS (recursive backtracker)
void  placeItems();                     // BFS: saida, chaves e guardas
void  buildLists();                     // display lists de paredes/piso/teto
bool  freeAt(float x, float z);         // colisao com a grade
void  tryMove(float nx, float nz);      // move deslizando nas paredes
#endif
