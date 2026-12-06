// ============================================================================
//  hud.cpp - HUD 2D, vinheta, titulo da fase e minimapa  [P01]
//  O minimapa usa glViewport + glOrtho num canto da tela.
// ============================================================================
#include "hud.h"
#include <cstdio>

static void drawText(float x, float y, const std::string &s, void *font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (size_t i = 0; i < s.size(); i++) glutBitmapCharacter(font, s[i]);
}
static void drawCentered(float y, const std::string &s, void *font = GLUT_BITMAP_HELVETICA_18) {
    int w = 0;
    for (size_t i = 0; i < s.size(); i++) w += glutBitmapWidth(font, s[i]);
    drawText((winW - w) / 2.0f, y, s, font);
}

// Vinheta: escurece as bordas da tela (da foco ao centro e da clima)
static void drawVignette() {
    float cx = winW / 2.0f, cy = winH / 2.0f, R = sqrtf(cx * cx + cy * cy) * 1.02f;
    const int N = 40;
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= N; i++) {
        float a = i * 6.2831853f / N, c = cosf(a), s = sinf(a);
        glColor4f(0, 0, 0, 0.0f);  glVertex2f(cx + c * R * 0.55f, cy + s * R * 0.55f);
        glColor4f(0, 0, 0, 0.78f); glVertex2f(cx + c * R, cy + s * R);
    }
    glEnd();
}

static void drawMinimap() {
    int S = 170;
    glViewport(winW - S - 10, winH - S - 10, S, S);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, mazeW, mazeH, 0, -1, 1);            // linha 0 no topo
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glColor4f(0, 0, 0, 0.6f);
    glBegin(GL_QUADS); glVertex2f(0,0); glVertex2f(mazeW,0); glVertex2f(mazeW,mazeH); glVertex2f(0,mazeH); glEnd();
    // paredes (cinza claro) e corredores (escuro), so nas celulas ja exploradas
    glBegin(GL_QUADS);
    for (int z = 0; z < mazeH; z++)
        for (int x = 0; x < mazeW; x++) {
            if (!explored[z][x]) continue;
            if (maze[z][x] == '#') glColor3f(0.35f, 0.35f, 0.4f); else glColor3f(0.12f, 0.12f, 0.15f);
            glVertex2f(x, z); glVertex2f(x+1, z); glVertex2f(x+1, z+1); glVertex2f(x, z+1);
        }
    glEnd();
    glPointSize(5);
    glBegin(GL_POINTS);
    glColor3f(1, 0.85f, 0.1f);
    for (int i = 0; i < numKeys; i++)
        if (!keys[i].got && explored[(int)keys[i].z][(int)keys[i].x]) glVertex2f(keys[i].x, keys[i].z);
    if (explored[(int)exitZ][(int)exitX]) { glColor3f(0.2f, 1, 0.3f); glVertex2f(exitX, exitZ); }
    glColor3f(0.2f, 0.6f, 1); glVertex2f(px, pz);
    glEnd();
    glBegin(GL_LINES);                              // direcao do jogador
    glVertex2f(px, pz); glVertex2f(px + cosf(yaw) * 1.5f, pz + sinf(yaw) * 1.5f);
    glEnd();
    glViewport(0, 0, winW, winH);
}

void drawHUD() {
    // Modo 2D: sem luz/textura/z-buffer/neblina, projecao ortografica em pixels
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, winW, 0, winH, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();

    if (state != INTRO) drawVignette();

    // --- barra de bateria: largura proporcional a carga; verde > amarelo > vermelho ---
    float pct = battery / 100.0f;
    float bx = 20, by = winH - 40, bw = 220, bh = 18;
    glColor4f(0, 0, 0, 0.6f);
    glBegin(GL_QUADS); glVertex2f(bx-3,by-3); glVertex2f(bx+bw+3,by-3); glVertex2f(bx+bw+3,by+bh+3); glVertex2f(bx-3,by+bh+3); glEnd();
    if (pct > 0.5f) glColor3f(0.2f, 0.9f, 0.2f); else if (pct > 0.2f) glColor3f(1, 0.8f, 0.1f); else glColor3f(1, 0.2f, 0.1f);
    glBegin(GL_QUADS); glVertex2f(bx,by); glVertex2f(bx+bw*pct,by); glVertex2f(bx+bw*pct,by+bh); glVertex2f(bx,by+bh); glEnd();
    char buf[160];
    glColor3f(1, 1, 1);
    snprintf(buf, sizeof buf, "Bateria: %d%% %s", (int)ceilf(battery), flashOn ? "" : "(lanterna OFF)");
    drawText(bx, by - 22, buf);
    snprintf(buf, sizeof buf, "Chaves: %d/%d     Fase %d/%d", keysGot, numKeys, level + 1, NUM_LEVELS);
    drawText(bx, by - 46, buf);
    if (state == PLAYING)
        drawText(20, 15, "WASD mover | mouse olhar | F ou clique: lanterna | M minimapa | N som | P print | R reiniciar | ESC sair", GLUT_BITMAP_HELVETICA_12);

    // --- titulo da fase (some suavemente no ultimo segundo) ---
    if (levelTitleT > 0 && state != WON && state != LOST) {
        float a = levelTitleT < 1.0f ? levelTitleT : 1.0f;
        glColor4f(1, 0.9f, 0.7f, a); drawCentered(winH * 0.62f, curLevel().name, GLUT_BITMAP_TIMES_ROMAN_24);
        glColor4f(0.9f, 0.9f, 0.9f, a); drawCentered(winH * 0.62f - 28, curLevel().subtitle);
    }
    // --- mensagens de estado (intro, bateria fraca, lanterna apagada, vitoria, derrota) ---
    if (state == INTRO) { glColor3f(1,1,1); drawCentered(winH - 80, "Memorize o caminho... (ESPACO pula)"); }
    if (state == PLAYING && battery > 0 && battery < BATT_FLICKER) { glColor3f(1, 0.3f, 0.2f); drawCentered(winH - 80, "BATERIA FRACA!"); }
    if (state == PLAYING && battery <= 0) { glColor3f(1, 0.2f, 0.2f); drawCentered(winH / 2.0f, "A lanterna apagou..."); }
    if (state == WON) {
        glColor3f(0.3f, 1, 0.4f);
        if (level < NUM_LEVELS - 1) {
            drawCentered(winH / 2.0f + 10, "FASE CONCLUIDA!");
            glColor3f(1,1,1); drawCentered(winH / 2.0f - 20, "ENTER: proxima fase   |   R: repetir");
        } else {
            drawCentered(winH / 2.0f + 10, "VOCE ESCAPOU DE TODAS AS FASES!");
            glColor3f(1,1,1); drawCentered(winH / 2.0f - 20, "ENTER: jogar de novo desde a Fase 1");
        }
    }
    if (state == LOST) { glColor3f(1, 0.25f, 0.2f); drawCentered(winH / 2.0f + 10, "FIM DE JOGO"); glColor3f(1,1,1); drawCentered(winH / 2.0f - 20, lostReason); drawCentered(winH / 2.0f - 50, "Aperte R para tentar de novo"); }

    // minimapa por ultimo: usa outro glViewport/glOrtho e restaura no fim
    if (showMinimap && state == PLAYING) drawMinimap();
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST);
}
