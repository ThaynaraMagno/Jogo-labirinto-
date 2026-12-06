// ============================================================================
//  maze.cpp - labirinto: geracao, itens, colisao e geometria  [P03/P04/P05]
// ============================================================================
#include "maze.h"
#include <cstdlib>
#include <vector>
#include <algorithm>

bool isWall(int x, int z) {
    if (x < 0 || z < 0 || x >= mazeW || z >= mazeH) return true;
    return maze[z][x] == '#';
}
float frand() { return rand() / (float)RAND_MAX; }

// ----------------------------------------------------------------------------
//  Geracao do labirinto (DFS / recursive backtracker)
// ----------------------------------------------------------------------------
void generateMaze() {
    for (int z = 0; z < MAX_MAZE; z++)
        for (int x = 0; x < MAX_MAZE; x++) { maze[z][x] = '#'; explored[z][x] = false; }

    // Comeca com tudo parede. A pilha 'st' guarda o caminho; a cada passo
    // escolhemos um vizinho (2 celulas de distancia) ainda nao visitado,
    // derrubamos a parede entre eles e avancamos. Sem vizinhos: volta (backtrack).
    std::vector<std::pair<int,int> > st;
    maze[1][1] = ' ';
    st.push_back(std::make_pair(1, 1));
    const int dx[4] = {2, -2, 0, 0}, dz[4] = {0, 0, 2, -2};
    while (!st.empty()) {
        int cx = st.back().first, cz = st.back().second;
        int order[4] = {0, 1, 2, 3};
        for (int i = 3; i > 0; i--) std::swap(order[i], order[rand() % (i + 1)]);
        bool moved = false;
        for (int k = 0; k < 4; k++) {
            int nx = cx + dx[order[k]], nz = cz + dz[order[k]];
            if (nx > 0 && nz > 0 && nx < mazeW - 1 && nz < mazeH - 1 && maze[nz][nx] == '#') {
                maze[cz + dz[order[k]] / 2][cx + dx[order[k]] / 2] = ' ';
                maze[nz][nx] = ' ';
                st.push_back(std::make_pair(nx, nz));
                moved = true;
                break;
            }
        }
        if (!moved) st.pop_back();
    }
    // abre alguns buracos extras para criar ciclos (mais divertido)
    for (int i = 0; i < mazeW / 2; i++) {
        int x = 1 + rand() % (mazeW - 2), z = 1 + rand() % (mazeH - 2);
        if (maze[z][x] == '#' && ((x % 2 == 1) != (z % 2 == 1))) maze[z][x] = ' ';
    }
}

// ----------------------------------------------------------------------------
//  BFS a partir do inicio: posiciona saida, chaves e guardas
// ----------------------------------------------------------------------------
void placeItems() {
    static int dist[MAX_MAZE][MAX_MAZE];
    for (int z = 0; z < MAX_MAZE; z++) for (int x = 0; x < MAX_MAZE; x++) dist[z][x] = -1;
    std::vector<std::pair<int,int> > q;
    q.push_back(std::make_pair(1, 1)); dist[1][1] = 0;
    for (size_t h = 0; h < q.size(); h++) {
        int cx = q[h].first, cz = q[h].second;
        const int dx[4] = {1, -1, 0, 0}, dz[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; k++) {
            int nx = cx + dx[k], nz = cz + dz[k];
            if (!isWall(nx, nz) && dist[nz][nx] < 0) {
                dist[nz][nx] = dist[cz][cx] + 1;
                q.push_back(std::make_pair(nx, nz));
            }
        }
    }
    // a saida fica na celula MAIS DISTANTE do inicio (maior distancia no BFS)
    int best = 0, ex = 1, ez = 1;
    for (size_t i = 0; i < q.size(); i++) {
        int x = q[i].first, z = q[i].second;
        if (dist[z][x] > best) { best = dist[z][x]; ex = x; ez = z; }
    }
    exitX = ex + 0.5f; exitZ = ez + 0.5f;

    // chaves: celulas com distancia entre 25% e 85% do maximo
    std::vector<std::pair<int,int> > cand, candG;
    for (size_t i = 0; i < q.size(); i++) {
        int x = q[i].first, z = q[i].second, d = dist[z][x];
        if (d > best * 0.25f && d < best * 0.85f && !(x == ex && z == ez)) cand.push_back(q[i]);
        if (d > best * 0.40f && !(x == ex && z == ez)) candG.push_back(q[i]);
    }
    if ((int)cand.size() < numKeys) cand = q;
    if ((int)candG.size() < numGuards) candG = q;
    for (int i = 0; i < numKeys; i++) {                 // sem repetir celula
        int idx = rand() % cand.size();
        keys[i].x = cand[idx].first + 0.5f; keys[i].z = cand[idx].second + 0.5f; keys[i].got = false;
        cand.erase(cand.begin() + idx);
    }
    for (int i = 0; i < numGuards; i++) {
        int idx = rand() % candG.size();
        Guard &g = guards[i];
        g.x = g.tx = candG[idx].first + 0.5f; g.z = g.tz = candG[idx].second + 0.5f;
        g.dx = 1; g.dz = 0;
        candG.erase(candG.begin() + idx);
    }
}

// ----------------------------------------------------------------------------
//  [P03/P04/P05] Geometria: quads subdivididos (a luz e calculada por vertice,
//  entao subdividir faz o brilho das tochas/lanterna ficar suave) - guardados
//  em display lists. Cada celula recebe uma variacao de tom (menos "chapado").
// ----------------------------------------------------------------------------
static void quadGrid(float x0, float y0, float z0, float ux, float uy, float uz,
                     float vx, float vy, float vz, float nx, float ny, float nz,
                     int n, float tu, float tv) {
    glNormal3f(nx, ny, nz);
    glBegin(GL_QUADS);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            float a0 = i / (float)n, a1 = (i + 1) / (float)n;
            float b0 = j / (float)n, b1 = (j + 1) / (float)n;
            glTexCoord2f(a0 * tu, b0 * tv); glVertex3f(x0 + ux*a0 + vx*b0, y0 + uy*a0 + vy*b0, z0 + uz*a0 + vz*b0);
            glTexCoord2f(a1 * tu, b0 * tv); glVertex3f(x0 + ux*a1 + vx*b0, y0 + uy*a1 + vy*b0, z0 + uz*a1 + vz*b0);
            glTexCoord2f(a1 * tu, b1 * tv); glVertex3f(x0 + ux*a1 + vx*b1, y0 + uy*a1 + vy*b1, z0 + uz*a1 + vz*b1);
            glTexCoord2f(a0 * tu, b1 * tv); glVertex3f(x0 + ux*a0 + vx*b1, y0 + uy*a0 + vy*b1, z0 + uz*a0 + vz*b1);
        }
    glEnd();
}
static float tint(int x, int z, int salt) {            // 0.78 .. 1.05, estavel
    unsigned h = (unsigned)(x * 73856093u) ^ (unsigned)(z * 19349663u) ^ (unsigned)(salt * 83492791u);
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return 0.78f + 0.27f * ((h & 1023) / 1023.0f);
}

void buildLists() {
    if (listWalls) glDeleteLists(listWalls, 3);
    listWalls = glGenLists(3); listFloor = listWalls + 1; listCeil = listWalls + 2;
    const int N = 6;                                    // subdivisao das faces

    glNewList(listWalls, GL_COMPILE);                   // so faces voltadas p/ corredores
    for (int z = 0; z < mazeH; z++)
        for (int x = 0; x < mazeW; x++) {
            if (maze[z][x] != '#') continue;
            float t;
            if (z > 0 && !isWall(x, z - 1)) { t = tint(x, z, 1); glColor3f(t, t, t);
                quadGrid(x, 0, z,   1,0,0,  0,WALL_H,0,  0,0,-1, N, 1, 1); }
            if (z < mazeH - 1 && !isWall(x, z + 1)) { t = tint(x, z, 2); glColor3f(t, t, t);
                quadGrid(x, 0, z+1, 1,0,0,  0,WALL_H,0,  0,0, 1, N, 1, 1); }
            if (x > 0 && !isWall(x - 1, z)) { t = tint(x, z, 3); glColor3f(t, t, t);
                quadGrid(x, 0, z,   0,0,1,  0,WALL_H,0, -1,0,0, N, 1, 1); }
            if (x < mazeW - 1 && !isWall(x + 1, z)) { t = tint(x, z, 4); glColor3f(t, t, t);
                quadGrid(x+1, 0, z, 0,0,1,  0,WALL_H,0,  1,0,0, N, 1, 1); }
        }
    glEndList();

    glNewList(listFloor, GL_COMPILE);
    for (int z = 0; z < mazeH; z++)
        for (int x = 0; x < mazeW; x++)
            if (maze[z][x] != '#') { float t = tint(x, z, 5); glColor3f(t, t, t);
                quadGrid(x, 0, z, 1,0,0, 0,0,1, 0,1,0, 4, 1, 1); }
    glEndList();

    glNewList(listCeil, GL_COMPILE);
    for (int z = 0; z < mazeH; z++)
        for (int x = 0; x < mazeW; x++)
            if (maze[z][x] != '#') { float t = tint(x, z, 6); glColor3f(t, t, t);
                quadGrid(x, WALL_H, z, 1,0,0, 0,0,1, 0,-1,0, 4, 1, 1); }
    glEndList();
}

// ----------------------------------------------------------------------------
//  Colisao com a grade (testa os 4 cantos; eixos separados = "desliza")
// ----------------------------------------------------------------------------
bool freeAt(float x, float z) {
    return !isWall((int)floorf(x - PLAYER_R), (int)floorf(z - PLAYER_R)) &&
           !isWall((int)floorf(x + PLAYER_R), (int)floorf(z - PLAYER_R)) &&
           !isWall((int)floorf(x - PLAYER_R), (int)floorf(z + PLAYER_R)) &&
           !isWall((int)floorf(x + PLAYER_R), (int)floorf(z + PLAYER_R));
}
void tryMove(float nx, float nz) {
    if (freeAt(nx, pz)) px = nx;
    if (freeAt(px, nz)) pz = nz;
}
