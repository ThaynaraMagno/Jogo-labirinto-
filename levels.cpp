// ============================================================================
//  levels.cpp - definicao das 3 fases e animacao das fontes de luz  [P04]
//   Fase 1: tochas de parede (luz quente tremulando)
//   Fase 2: neons coloridos + luzes de emergencia girando (algumas falhando)
//   Fase 3: ceu aberto, luz DIRECIONAL da lua + vaga-lumes se movendo
// ============================================================================
#include "levels.h"
#include "maze.h"
#include <cstdlib>
#include <vector>

const LevelDef LEVELS[NUM_LEVELS] = {
  { "FASE 1 - CATACUMBAS",
    "Tochas antigas ainda ardem... mas so a lanterna mostra o caminho.",
    17, 3, 1, 14, 1.00f, 0.50f,
    {0.07f, 0.05f, 0.04f}, {0.020f, 0.012f, 0.010f}, 0.15f,
    true, false, {0, 0, 0},
    LS_TORCH, {1.00f, 0.55f, 0.20f}, 24.0f },

  { "FASE 2 - LABORATORIO",
    "Neons falhando e alarmes ligados. O guarda ficou mais rapido.",
    21, 4, 1, 16, 1.25f, 0.55f,
    {0.07f, 0.10f, 0.15f}, {0.010f, 0.015f, 0.025f}, 0.10f,
    true, false, {0, 0, 0},
    LS_NEON, {0.20f, 0.80f, 1.00f}, 70.0f },

  { "FASE 3 - JARDIM SOB A LUA",
    "Ceu aberto, vaga-lumes... e dois guardas. Nao desperdice a bateria.",
    25, 5, 2, 10, 1.10f, 0.60f,
    {0.10f, 0.13f, 0.20f}, {0.012f, 0.020f, 0.045f}, 0.065f,
    false, true, {0.42f, 0.52f, 0.85f},
    LS_FIREFLY, {0.80f, 1.00f, 0.30f}, 12.0f }
};

void placeLamps() {
    const LevelDef &L = curLevel();
    numLamps = 0;
    std::vector<std::pair<int,int> > open;
    for (int z = 0; z < mazeH; z++)
        for (int x = 0; x < mazeW; x++)
            if (!isWall(x, z)) open.push_back(std::make_pair(x, z));

    const float neonPal[4][3] = {{0.2f,0.8f,1.0f},{1.0f,0.25f,0.8f},{0.3f,1.0f,0.5f},{0.9f,0.95f,1.0f}};
    const int dxs[4] = {1, -1, 0, 0}, dzs[4] = {0, 0, 1, -1};
    float spacing = (L.lampStyle == LS_TORCH) ? 3.0f : (L.lampStyle == LS_NEON ? 4.0f : 1.0f);

    int attempts = 0;
    while (numLamps < L.numLamps && attempts < 4000) {
        attempts++;
        if (attempts % 700 == 0 && spacing > 1.0f) spacing -= 1.0f;
        std::pair<int,int> c = open[rand() % open.size()];
        int cx = c.first, cz = c.second;
        if (numLamps == 0 && abs(cx - 1) + abs(cz - 1) > 4) continue;   // 1a luz perto do inicio
        bool ok = true;
        for (int j = 0; j < numLamps; j++)
            if (fabsf(lamps[j].bx - (cx + 0.5f)) + fabsf(lamps[j].bz - (cz + 0.5f)) < spacing) ok = false;
        if (!ok) continue;

        Lamp lp = {};
        lp.bx = cx + 0.5f; lp.bz = cz + 0.5f;
        lp.phase = frand() * 6.2832f; lp.k = 1.0f;
        lp.style = L.lampStyle;
        lp.r = L.lampCol[0]; lp.g = L.lampCol[1]; lp.b = L.lampCol[2];

        if (L.lampStyle == LS_TORCH) {                       // presa na parede
            int dir = -1, start = rand() % 4;
            for (int k = 0; k < 4; k++) { int d = (start + k) % 4; if (isWall(cx + dxs[d], cz + dzs[d])) { dir = d; break; } }
            if (dir < 0) continue;
            lp.wdx = dxs[dir]; lp.wdz = dzs[dir];
            lp.x = lp.bx + 0.40f * lp.wdx; lp.z = lp.bz + 0.40f * lp.wdz; lp.y = 1.0f;
        } else if (L.lampStyle == LS_NEON) {                  // no teto
            lp.x = lp.bx; lp.z = lp.bz; lp.y = WALL_H - 0.10f;
            if (numLamps % 5 == 4) { lp.style = LS_ALARM; lp.r = 1.0f; lp.g = 0.1f; lp.b = 0.05f; }
            else { const float *p = neonPal[numLamps % 4]; lp.r = p[0]; lp.g = p[1]; lp.b = p[2]; }
        } else {                                              // vaga-lume
            lp.x = lp.bx; lp.z = lp.bz; lp.y = 0.5f;
        }
        lamps[numLamps++] = lp;
    }
}

void updateLamps(float t) {
    for (int i = 0; i < numLamps; i++) {
        Lamp &l = lamps[i];
        switch (l.style) {
        case LS_TORCH: {                                      // chama tremulando
            float f = 0.80f + 0.18f * sinf(t * 13 + l.phase) * sinf(t * 7.3f + l.phase * 2)
                            + 0.08f * sinf(t * 31 + l.phase * 5);
            l.k = f < 0.45f ? 0.45f : f;
            break; }
        case LS_NEON: {
            if (i % 4 == 1) {                                 // lampada defeituosa
                float c = fmodf(t * 0.5f + l.phase, 4.0f);
                l.k = (c < 0.30f) ? ((sinf(t * 90 + l.phase) > 0) ? 1.0f : 0.05f) : 1.0f;
            } else l.k = 0.88f + 0.12f * sinf(t * 2 + l.phase);
            break; }
        case LS_ALARM: {                                      // farol giratorio
            float s = sinf(t * 3.2f + l.phase); s = s > 0 ? s : 0;
            l.k = 0.15f + 1.1f * s * s;
            break; }
        case LS_FIREFLY: {                                    // voa em lacos pela celula
            l.x = l.bx + 0.33f * sinf(t * 0.7f + l.phase);
            l.z = l.bz + 0.33f * cosf(t * 0.9f + l.phase * 1.7f);
            l.y = 0.45f + 0.22f * sinf(t * 1.3f + l.phase * 3);
            l.k = 0.75f + 0.25f * sinf(t * 5 + l.phase);
            break; }
        }
    }
}
