// ============================================================================
//  LABIRINTO 3D - Projeto final de Computacao Grafica (OpenGL 2.1, GLUT)
//
//  Objetivo: achar todas as chaves e chegar a saida ANTES da bateria da
//  lanterna acabar. Se a bateria chegar a 0%, a lanterna desliga e o jogador
//  fica perdido de vez (game over). Tres fases, cada uma com iluminacao propria.
//
//  Modulos:
//   main.cpp      - estado global, logica (update), render (display), entrada
//   maze.cpp      - labirinto: geracao, itens, colisao, geometria
//   levels.cpp    - [P04] definicao das 3 fases e animacao das luzes
//   lights.cpp    - [P04] lanterna, luzes da fase, lua, materiais, neblina
//   textures.cpp  - [P05] texturas
//   entities.cpp  - [P06] Bezier, [P02] guardas, chaves, halos, ceu
//   audio.cpp     - sons sintetizados (miniaudio)
//   hud.cpp       - HUD, vinheta e minimapa
//
//  Compilar: make   (ou: g++ *.cpp -o labirinto -lGL -lGLU -lglut -ldl -lpthread)
//  Opcoes:   ./labirinto [1|2|3] [--skip] [--shot arq.bmp] [--t segundos]
//            ./labirinto --export-textures   (gera texturas/*.bmp)
// ============================================================================
#include "game.h"
#include "maze.h"
#include "levels.h"
#include "lights.h"
#include "textures.h"
#include "entities.h"
#include "audio.h"
#include "hud.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>

// ----------------------------------------------------------------------------
//  Definicao do estado global (declarado como extern em game.h)
// ----------------------------------------------------------------------------
State state = INTRO;
std::string lostReason;
int  level = 0, mazeW = 17, mazeH = 17, numKeys = 3, numGuards = 1, numLamps = 0;
char maze[MAX_MAZE][MAX_MAZE];
bool explored[MAX_MAZE][MAX_MAZE];
Key  keys[MAX_KEYS];
int  keysGot = 0;
float exitX, exitZ;
Guard guards[MAX_GUARDS];
Lamp  lamps[MAX_LAMPS];
float px, pz, yaw, pitch = 0.0f;
float battery = 100.0f;
bool  flashOn = true;
float darkTimer = 0.0f, flickerMul = 1.0f, flickerClock = 0.0f;
float worldFade = 1.0f;
float introT = 0.0f, levelTitleT = 0.0f;
bool keyDown[256] = {false}, specialDown[256] = {false};
bool mouseCapture = true, showMinimap = true, ignoreWarp = false;
int  winW = 1024, winH = 640;
GLuint texWall[NUM_LEVELS], texFloor[NUM_LEVELS], texCeil[NUM_LEVELS], texGlow, texOrb;
GLuint listWalls = 0, listFloor = 0, listCeil = 0;
float timeNow = 0.0f;
int   lastMs = 0;

// estado local do main
static float stepTimer = 0.0f, beepTimer = 0.0f;
static bool  wantShot = false, shotAndExit = false;
static const char *shotFile = NULL;
static float shotAt = 2.0f;
static int   shotCount = 0;

// ----------------------------------------------------------------------------
//  Nova partida na fase 'level'
// ----------------------------------------------------------------------------
void newGame() {
    const LevelDef &L = curLevel();
    mazeW = mazeH = L.size; numKeys = L.numKeys; numGuards = L.numGuards;
    generateMaze();
    placeItems();
    placeLamps();
    buildLists();
    px = pz = 1.5f; pitch = 0.0f;
    yaw = !isWall(2, 1) ? 0.0f : (float)M_PI / 2;
    battery = 100.0f; flashOn = true; darkTimer = 0.0f; worldFade = 1.0f;
    keysGot = 0; introT = 0.0f; state = INTRO; lostReason.clear();
    levelTitleT = INTRO_DUR + 3.5f;
    stepTimer = beepTimer = 0.0f;
    audioSetLevel(level); audioSetGuard(0.0f);
}

// ----------------------------------------------------------------------------
//  Captura de tela (.bmp) - util para os prints do README
// ----------------------------------------------------------------------------
static void saveBMP(const char *fn) {
    int w = winW, h = winH, row = (w * 3 + 3) & ~3;
    std::vector<unsigned char> raw(w * h * 3), out(row * h, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, raw.data());
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {                    // RGB -> BGR (BMP e de baixo p/ cima)
            out[y * row + x * 3 + 0] = raw[(y * w + x) * 3 + 2];
            out[y * row + x * 3 + 1] = raw[(y * w + x) * 3 + 1];
            out[y * row + x * 3 + 2] = raw[(y * w + x) * 3 + 0];
        }
    FILE *f = fopen(fn, "wb");
    if (!f) { printf("[print] nao consegui criar %s\n", fn); return; }
    unsigned char hdr[54] = {'B','M'};
    unsigned size = 54 + row * h;
    memcpy(hdr + 2, &size, 4); unsigned off = 54; memcpy(hdr + 10, &off, 4);
    unsigned dib = 40; memcpy(hdr + 14, &dib, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    unsigned short pl = 1, bpp = 24; memcpy(hdr + 26, &pl, 2); memcpy(hdr + 28, &bpp, 2);
    unsigned isz = row * h; memcpy(hdr + 34, &isz, 4);
    fwrite(hdr, 1, 54, f); fwrite(out.data(), 1, out.size(), f); fclose(f);
    printf("[print] salvo em %s\n", fn);
}

// ----------------------------------------------------------------------------
//  Atualizacao logica (chamada a cada ~16 ms)
// ----------------------------------------------------------------------------
void update(float dt) {
    timeNow += dt;
    if (levelTitleT > 0) levelTitleT -= dt;
    updateLamps(timeNow);
    if (shotFile && timeNow >= shotAt) wantShot = true;

    if (state == INTRO) {
        introT += dt / INTRO_DUR;
        if (introT >= 1.0f) { state = PLAYING; if (levelTitleT > 3.5f) levelTitleT = 3.5f; }
        return;
    }
    if (state != PLAYING) { audioSetGuard(0.0f); return; }

    // --- movimento ---
    if (keyDown['q'] || specialDown[GLUT_KEY_LEFT])  yaw -= TURN_SPEED * dt;
    if (keyDown['e'] || specialDown[GLUT_KEY_RIGHT]) yaw += TURN_SPEED * dt;
    if (specialDown[GLUT_KEY_PAGE_UP])   pitch += 1.2f * dt;     // olhar p/ cima
    if (specialDown[GLUT_KEY_PAGE_DOWN]) pitch -= 1.2f * dt;     // olhar p/ baixo
    if (pitch > 1.0f)  pitch = 1.0f;
    if (pitch < -1.0f) pitch = -1.0f;
    float fx = cosf(yaw), fz = sinf(yaw), rx = -fz, rz = fx;
    float mx = 0, mz = 0;
    if (keyDown['w'] || specialDown[GLUT_KEY_UP])   { mx += fx; mz += fz; }
    if (keyDown['s'] || specialDown[GLUT_KEY_DOWN]) { mx -= fx; mz -= fz; }
    if (keyDown['d']) { mx += rx; mz += rz; }
    if (keyDown['a']) { mx -= rx; mz -= rz; }
    float len = sqrtf(mx*mx + mz*mz);
    if (len > 0) {
        float ox = px, oz = pz;
        tryMove(px + mx / len * MOVE_SPEED * dt, pz + mz / len * MOVE_SPEED * dt);
        if (fabsf(px - ox) + fabsf(pz - oz) > 1e-4f) {              // passos
            stepTimer += dt;
            if (stepTimer > 0.42f) { stepTimer = 0; audioPlay(SFX_STEP, 0.5f); }
        }
    } else stepTimer = 0.3f;

    // --- neblina do minimapa ---
    for (int z = (int)pz - 2; z <= (int)pz + 2; z++)
        for (int x = (int)px - 2; x <= (int)px + 2; x++)
            if (x >= 0 && z >= 0 && x < mazeW && z < mazeH) explored[z][x] = true;

    // --- BATERIA: so gasta com a lanterna ligada ---
    if (battery > 0.0f) {
        if (flashOn) battery -= curLevel().battDrain * dt;
        if (battery <= 0.0f) { battery = 0.0f; flashOn = false; audioPlay(SFX_CLICK_OFF); }   // desliga sozinha
    }
    // piscar + bipe quando esta acabando
    if (battery > 0 && battery < BATT_FLICKER && flashOn) {
        flickerClock -= dt;
        if (flickerClock <= 0) { flickerMul = 0.2f + 0.8f * frand(); flickerClock = 0.05f + 0.12f * frand(); }
        beepTimer -= dt;
        if (beepTimer <= 0) { audioPlay(SFX_BEEP); beepTimer = 2.0f; }
    } else flickerMul = 1.0f;

    // Bateria zerada: as luzes do mundo se apagam e o jogador esta perdido de vez
    if (battery <= 0.0f) {
        darkTimer += dt;
        worldFade = 1.0f - darkTimer / DARK_TIME; if (worldFade < 0) worldFade = 0;
        if (darkTimer >= DARK_TIME) {
            state = LOST; lostReason = "A bateria acabou. Voce esta perdido para sempre...";
            audioPlay(SFX_LOSE);
        }
    } else worldFade = 1.0f;

    // --- chaves ---
    for (int i = 0; i < numKeys; i++) {
        if (keys[i].got) continue;
        float dx = keys[i].x - px, dz = keys[i].z - pz;
        if (dx*dx + dz*dz < 0.4f * 0.4f) { keys[i].got = true; keysGot++; audioPlay(SFX_KEY); }
    }
    // --- saida ---
    float dxe = exitX - px, dze = exitZ - pz;
    if (dxe*dxe + dze*dze < 0.45f * 0.45f && keysGot == numKeys) { state = WON; audioPlay(SFX_WIN); }

    // --- guardas ---
    float nearest = 1e9f;
    for (int i = 0; i < numGuards; i++) {
        updateGuard(guards[i], dt);
        float dgx = guards[i].x - px, dgz = guards[i].z - pz, d2 = dgx*dgx + dgz*dgz;
        if (d2 < nearest) nearest = d2;
        if (d2 < 0.5f * 0.5f && state == PLAYING) { state = LOST; lostReason = "O guarda pegou voce!"; audioPlay(SFX_LOSE); }
    }
    audioSetGuard(1.0f - sqrtf(nearest) / 6.0f);        // 6 celulas ou menos: batimentos
}

// ----------------------------------------------------------------------------
//  [P01/P02/P03/P04] Render
// ----------------------------------------------------------------------------
void display() {
    const LevelDef &L = curLevel();
    bool intro = (state == INTRO);
    glClearColor(L.fog[0], L.fog[1], L.fog[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);     // [P03] limpa z-buffer

    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(70.0, winW / (double)winH, 0.05, 120.0); // [P02]
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();

    setupFlashlight(intro);          // antes do gluLookAt: luz presa a camera

    // ---------- Camera [P02]/[P06] ----------
    float ex, ey, ez, tx, ty, tz;
    if (intro) {
        float S = (float)mazeW;
        V3 p0 = {-6, S + 1, -6}, p1 = {S + 8, S + 5, 0},
           p2 = {S + 6, S * 0.7f, S + 6}, p3 = {px, EYE_H, pz};
        float t = introT, te = t * t * (3 - 2 * t);          // ease in/out
        V3 e = bezier(p0, p1, p2, p3, te);
        float ft = te * te;                                  // olha p/ o centro, depois p/ frente
        ex = e.x; ey = e.y; ez = e.z;
        tx = (S / 2) * (1 - ft) + (px + cosf(yaw)) * ft;
        ty = EYE_H * ft;
        tz = (S / 2) * (1 - ft) + (pz + sinf(yaw)) * ft;
    } else {
        // olhar 3D completo: yaw (esq/dir) + pitch (cima/baixo)
        ex = px; ey = EYE_H; ez = pz;
        tx = px + cosf(yaw) * cosf(pitch); ty = EYE_H + sinf(pitch); tz = pz + sinf(yaw) * cosf(pitch);
    }
    if (L.moon) {                                            // ceu: so a rotacao da camera
        glPushMatrix(); glLoadIdentity();
        gluLookAt(0, 0, 0, tx - ex, ty - ey, tz - ez, 0, 1, 0);
        drawSky();
        glPopMatrix();
    }
    gluLookAt(ex, ey, ez, tx, ty, tz, 0, 1, 0);

    setupWorldLights(intro, intro ? 1.0f : worldFade);       // depois do gluLookAt
    setupRenderState(intro);

    // ---------- Cena ----------
    glEnable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glBindTexture(GL_TEXTURE_2D, texWall[level]);  glCallList(listWalls);
    glBindTexture(GL_TEXTURE_2D, texFloor[level]); glCallList(listFloor);
    if (L.ceiling && !intro) { glBindTexture(GL_TEXTURE_2D, texCeil[level]); glCallList(listCeil); }
    glDisable(GL_TEXTURE_2D);

    drawKeys();
    drawExit();
    for (int i = 0; i < numGuards; i++) drawGuard(guards[i]);
    drawLamps();
    drawGlows();                                             // halos aditivos (por ultimo)

    drawHUD();
    if (wantShot) {
        char name[64];
        if (shotFile) snprintf(name, sizeof name, "%s", shotFile);
        else snprintf(name, sizeof name, "print_%02d.bmp", ++shotCount);
        saveBMP(name);
        wantShot = false;
        if (shotAndExit) exit(0);
    }
    glutSwapBuffers();                                       // [P01] double buffer
}

// ----------------------------------------------------------------------------
//  [P01] Entrada e janela
// ----------------------------------------------------------------------------
void reshape(int w, int h) { winW = w; winH = h > 0 ? h : 1; glViewport(0, 0, winW, winH); }

// liga/desliga a lanterna (tecla F ou botao esquerdo do mouse)
static void toggleFlash() {
    if (state != PLAYING || battery <= 0) return;
    flashOn = !flashOn;
    audioPlay(flashOn ? SFX_CLICK_ON : SFX_CLICK_OFF);
}
// [P01] callback do botao do mouse (como no double.c da Pratica 01)
void mouse(int button, int st, int, int) {
    if (button == GLUT_LEFT_BUTTON && st == GLUT_DOWN) toggleFlash();
}

void keyboard(unsigned char c, int, int) {
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    keyDown[c] = true;
    if (c == 27) exit(0);
    if (c == ' ' && state == INTRO) { introT = 1.0f; }
    if (c == 'f') toggleFlash();
    if (c == 'm') showMinimap = !showMinimap;
    if (c == 'n') audioToggleMute();
    if (c == 'p') wantShot = true;
    if (c == 'c') { mouseCapture = !mouseCapture; glutSetCursor(mouseCapture ? GLUT_CURSOR_NONE : GLUT_CURSOR_INHERIT); }
    if (c == 'r') newGame();
    if (c == 13 && state == WON) { level = (level + 1) % NUM_LEVELS; newGame(); }     // ENTER: proxima fase
    if (c == 13 && state == LOST) newGame();
    if (c >= '1' && c <= '3') { level = c - '1'; newGame(); }                       // atalho p/ apresentar
}
void keyboardUp(unsigned char c, int, int) {
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    keyDown[c] = false;
}
void specialKey(int k, int, int)   { if (k < 256) specialDown[k] = true; }
void specialKeyUp(int k, int, int) { if (k < 256) specialDown[k] = false; }

void passiveMotion(int x, int y) {
    if (!mouseCapture || state != PLAYING) return;
    if (ignoreWarp) { ignoreWarp = false; return; }
    int cx = winW / 2, cy = winH / 2;
    if (x == cx && y == cy) return;
    yaw += (x - cx) * MOUSE_SENS;
    pitch -= (y - cy) * MOUSE_SENS;                      // mouse p/ cima = olhar p/ cima
    if (pitch > 1.0f)  pitch = 1.0f;
    if (pitch < -1.0f) pitch = -1.0f;
    ignoreWarp = true;
    glutWarpPointer(cx, cy);
}

void timer(int) {
    int ms = glutGet(GLUT_ELAPSED_TIME);
    float dt = (ms - lastMs) / 1000.0f; lastMs = ms;
    if (dt > 0.1f) dt = 0.1f;
    update(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));
    // --export-textures: gera texturas/*.bmp e sai (nao precisa de janela/GL)
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--export-textures")) {
            const char *nm[9] = {"wall1","floor1","ceiling1","wall2","floor2","ceiling2","wall3","floor3","orb"};
            for (int k = 0; k < 9; k++) {
                char p[64]; snprintf(p, sizeof p, "texturas/%s.bmp", nm[k]);
                printf("%s: %s\n", p, exportProceduralBMP(k, p) ? "ok" : "ERRO (a pasta texturas/ existe?)");
            }
            return 0;
        }
    glutInit(&argc, argv);
    bool skip = false;
    for (int i = 1; i < argc; i++) {                          // opcoes de linha de comando
        if (argv[i][0] >= '1' && argv[i][0] <= '3' && argv[i][1] == 0) level = argv[i][0] - '1';
        else if (!strcmp(argv[i], "--skip")) skip = true;
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shotFile = argv[++i]; shotAndExit = true; }
        else if (!strcmp(argv[i], "--t") && i + 1 < argc) shotAt = (float)atof(argv[++i]);
    }
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);   // [P01][P03]
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Labirinto 3D");
    printf("[GL] versao: %s | placa: %s\n", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));
    printf("[GL] o jogo usa apenas o pipeline FIXO do OpenGL 2.1 (sem shaders/VBO/VAO).\n");

    // Texturas carregadas de ARQUIVO (stb_image). Troque os .bmp/.png/.jpg da
    // pasta texturas/ por imagens suas; se faltar algum, usa a procedural.
    const char *wf[3] = {"texturas/wall1.bmp", "texturas/wall2.bmp", "texturas/wall3.bmp"};
    const char *ff[3] = {"texturas/floor1.bmp", "texturas/floor2.bmp", "texturas/floor3.bmp"};
    const char *cf[3] = {"texturas/ceiling1.bmp", "texturas/ceiling2.bmp", "texturas/ceiling1.bmp"};
    const int wk[3] = {0, 3, 6}, fk[3] = {1, 4, 7}, ck[3] = {2, 5, 2};
    for (int i = 0; i < NUM_LEVELS; i++) {
        texWall[i] = loadTexture(wf[i], wk[i]);
        texFloor[i] = loadTexture(ff[i], fk[i]);
        texCeil[i] = loadTexture(cf[i], ck[i]);
    }
    texOrb = loadTexture("texturas/orb.bmp", 8);
    texGlow = makeGlowTexture();
    audioInit();

    glutIgnoreKeyRepeat(1);
    if (!shotFile) glutSetCursor(GLUT_CURSOR_NONE);
    newGame();
    if (skip) { introT = 1.0f; state = PLAYING; levelTitleT = 3.5f; }

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKey);
    glutSpecialUpFunc(specialKeyUp);
    glutPassiveMotionFunc(passiveMotion);
    glutMouseFunc(mouse);                                       // [P01] botao do mouse
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
