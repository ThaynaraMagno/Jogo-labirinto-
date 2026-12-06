// ============================================================================
//  game.h - constantes, tipos e estado global COMPARTILHADO entre os modulos.
//  (As variaveis sao declaradas aqui com 'extern' e definidas em main.cpp.)
// ============================================================================
#ifndef GAME_H
#define GAME_H

#define _USE_MATH_DEFINES          // M_PI no Windows/MSVC
#include <cmath>
#include <string>
#include <GL/glut.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ----------------------------------------------------------------------------
//  Limites e constantes de jogo (o que muda por fase fica em levels.cpp)
// ----------------------------------------------------------------------------
const int   MAX_MAZE = 31, MAX_KEYS = 6, MAX_GUARDS = 2, MAX_LAMPS = 24;
const int   NUM_LEVELS = 3;
const float WALL_H = 1.5f;              // altura das paredes
const float EYE_H = 0.75f;              // altura dos olhos
const float PLAYER_R = 0.22f;           // raio de colisao
const float MOVE_SPEED = 2.0f;          // celulas por segundo
const float TURN_SPEED = 1.9f;          // rad/s (teclas)
const float MOUSE_SENS = 0.0030f;
const float BATT_FLICKER = 15.0f;       // abaixo disso a lanterna pisca
const float DARK_TIME = 5.0f;           // seg ate "perdido de vez" apos bateria 0
const float INTRO_DUR = 7.0f;           // duracao da intro (Bezier)
const float MOON_DIR[3] = {-0.35f, 0.75f, -0.55f};   // direcao da lua (fase 3)

// ----------------------------------------------------------------------------
//  Tipos
// ----------------------------------------------------------------------------
enum State { INTRO, PLAYING, WON, LOST };
enum LampStyle { LS_TORCH, LS_NEON, LS_FIREFLY, LS_ALARM };

struct Key   { float x, z; bool got; };
struct Guard { float x, z, tx, tz, dx, dz; };
struct V3    { float x, y, z; };

// Fonte de luz da FASE (tocha, neon, vaga-lume...). So as 6 mais proximas do
// jogador viram luzes OpenGL a cada quadro (o OpenGL so tem 8: GL_LIGHT0-7).
struct Lamp {
    float x, y, z;          // posicao atual
    float r, g, b;          // cor base
    int   style;
    float phase;            // fase aleatoria (animacao)
    float k;                // intensidade atual 0..1+
    float bx, bz;           // centro da celula (vaga-lume gira em torno)
    int   wdx, wdz;         // direcao da parede (tocha)
};

// Parametros de cada fase
struct LevelDef {
    const char *name, *subtitle;
    int   size, numKeys, numGuards, numLamps;
    float guardSpeed, battDrain;     // battDrain = % por segundo
    float amb[3];                    // luz ambiente global
    float fog[3]; float fogDensity;  // neblina (e cor de fundo)
    bool  ceiling, moon;             // teto? luz direcional da lua?
    float moonCol[3];
    int   lampStyle;
    float lampCol[3];
    float shininess;                 // brilho especular dos materiais
};
extern const LevelDef LEVELS[NUM_LEVELS];

// ----------------------------------------------------------------------------
//  Estado global (definido em main.cpp)
// ----------------------------------------------------------------------------
extern State state;
extern std::string lostReason;
extern int   level, mazeW, mazeH, numKeys, numGuards, numLamps;

extern char maze[MAX_MAZE][MAX_MAZE];       // '#' parede, ' ' corredor
extern bool explored[MAX_MAZE][MAX_MAZE];   // neblina do minimapa
extern Key   keys[MAX_KEYS];
extern int   keysGot;
extern float exitX, exitZ;
extern Guard guards[MAX_GUARDS];
extern Lamp  lamps[MAX_LAMPS];

extern float px, pz, yaw, pitch;        // jogador (yaw = esq/dir, pitch = cima/baixo)
extern float battery;                   // 0..100
extern bool  flashOn;
extern float darkTimer, flickerMul, flickerClock;
extern float worldFade;                 // 1 = normal; cai a 0 quando a bateria acaba
extern float introT;                    // progresso da intro (0..1)
extern float levelTitleT;               // tempo restante do titulo da fase

extern bool keyDown[256], specialDown[256];
extern bool mouseCapture, showMinimap, ignoreWarp;
extern int  winW, winH;

extern GLuint texWall[NUM_LEVELS], texFloor[NUM_LEVELS], texCeil[NUM_LEVELS], texGlow, texOrb;
extern GLuint listWalls, listFloor, listCeil;
extern float timeNow;                   // segundos desde o inicio
extern int   lastMs;

inline const LevelDef &curLevel() { return LEVELS[level]; }

#endif
