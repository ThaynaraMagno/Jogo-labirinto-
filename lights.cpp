// ============================================================================
//  lights.cpp - [P04] Iluminacao e sombreamento
//   GL_LIGHT0 : lanterna (spot) presa a camera, afetada pela BATERIA
//   GL_LIGHT1 : luz pontual na saida (vermelha = trancada, verde = aberta)
//   GL_LIGHT2 : (fase 3) luz DIRECIONAL da lua (w = 0)
//   GL_LIGHT2/3..7 : as lampadas da fase mais PROXIMAS do jogador
//  O OpenGL fixo so tem 8 luzes. Por isso, a cada quadro escolhemos as mais
//  proximas (light culling) e desligamos as outras.
// ============================================================================
#include "lights.h"
#include <vector>
#include <algorithm>
#ifndef GL_LIGHT_MODEL_COLOR_CONTROL
#define GL_LIGHT_MODEL_COLOR_CONTROL 0x81F8
#endif
#ifndef GL_SEPARATE_SPECULAR_COLOR
#define GL_SEPARATE_SPECULAR_COLOR 0x81FA
#endif
// ---------- Lanterna: luz fixa NA CAMERA (posicao definida antes do gluLookAt)
void setupFlashlight(bool intro) {
    bool viva = (!intro && flashOn && battery > 0.0f);
    GLfloat lpos[] = {0, 0, 0, 1}, ldir[] = {0, 0, -1};
    glLightfv(GL_LIGHT0, GL_POSITION, lpos);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, ldir);
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 32.0f);
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, 12.0f);
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.5f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.20f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.10f);
    // intensidade cai com a bateria + pisca no final
    float k = (0.35f + 0.65f * battery / 100.0f) * flickerMul;
    GLfloat ldif[] = {1.0f * k, 0.95f * k, 0.8f * k, 1}, lspec[] = {k, k, k, 1}, lamb[] = {0, 0, 0, 1};
    glLightfv(GL_LIGHT0, GL_DIFFUSE, ldif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lspec);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lamb);
    if (viva) glEnable(GL_LIGHT0); else glDisable(GL_LIGHT0);
}

// ---------- Luzes do MUNDO (coordenadas do mundo, apos o gluLookAt)
void setupWorldLights(bool intro, float fade) {
    const LevelDef &L = curLevel();
    GLfloat zero[] = {0, 0, 0, 1};

    // luz ambiente global (na intro fica mais clara para mostrar o mapa)
    float a = (intro ? 5.0f : 1.0f) * fade;
    GLfloat gamb[] = {L.amb[0] * a, L.amb[1] * a, L.amb[2] * a, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, gamb);

    // luz da saida (GL_LIGHT1)
    bool open = (keysGot == numKeys);
    GLfloat epos[] = {exitX, 1.0f, exitZ, 1};
    GLfloat ecol[] = {(open ? 0.0f : 0.9f) * fade, (open ? 0.9f : 0.0f) * fade, 0.1f * fade, 1};
    glLightfv(GL_LIGHT1, GL_POSITION, epos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, ecol);
    glLightfv(GL_LIGHT1, GL_AMBIENT, zero);
    glLightfv(GL_LIGHT1, GL_SPECULAR, zero);
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.5f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.6f);
    if (fade > 0.0f) glEnable(GL_LIGHT1); else glDisable(GL_LIGHT1);

    // lua: luz DIRECIONAL (w = 0 => posicao e na verdade uma direcao)
    int first = 2;
    if (L.moon) {
        float m = fade * (intro ? 1.6f : 1.0f);
        GLfloat mdir[] = {MOON_DIR[0], MOON_DIR[1], MOON_DIR[2], 0.0f};
        GLfloat mdif[] = {L.moonCol[0] * m, L.moonCol[1] * m, L.moonCol[2] * m, 1};
        GLfloat mspc[] = {0.10f * m, 0.12f * m, 0.20f * m, 1};
        glLightfv(GL_LIGHT2, GL_POSITION, mdir);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, mdif);
        glLightfv(GL_LIGHT2, GL_SPECULAR, mspc);
        glLightfv(GL_LIGHT2, GL_AMBIENT, zero);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0f);
        glEnable(GL_LIGHT2);
        first = 3;
    } else glDisable(GL_LIGHT2);

    // lampadas da fase: escolhe as mais proximas do jogador
    int slots = 8 - first;
    std::vector<std::pair<float,int> > order;
    for (int i = 0; i < numLamps; i++) {
        float dx = lamps[i].x - px, dz = lamps[i].z - pz;
        order.push_back(std::make_pair(dx * dx + dz * dz, i));
    }
    std::sort(order.begin(), order.end());
    for (int s = 0; s < slots; s++) {
        GLenum id = GL_LIGHT0 + first + s;
        if (s >= (int)order.size()) { glDisable(id); continue; }
        const Lamp &l = lamps[order[s].second];
        float gain, c0 = 1.0f, c1 = 0.9f, c2 = 1.3f;
        switch (l.style) {
            case LS_TORCH:   gain = 2.6f; c1 = 0.90f; c2 = 1.30f; break;
            case LS_NEON:    gain = 3.4f; c1 = 0.55f; c2 = 0.90f; break;
            case LS_ALARM:   gain = 3.6f; c1 = 0.45f; c2 = 0.70f; break;
            default:         gain = 3.2f; c1 = 1.60f; c2 = 2.40f; break;   // vaga-lume
        }
        float kk = l.k * gain * fade;
        GLfloat pos[] = {l.x, l.y, l.z, 1};
        GLfloat dif[] = {l.r * kk, l.g * kk, l.b * kk, 1};
        GLfloat spc[] = {l.r * kk * 0.6f, l.g * kk * 0.6f, l.b * kk * 0.6f, 1};
        glLightfv(id, GL_POSITION, pos);
        glLightfv(id, GL_DIFFUSE, dif);
        glLightfv(id, GL_SPECULAR, spc);
        glLightfv(id, GL_AMBIENT, zero);
        glLightf(id, GL_SPOT_CUTOFF, 180.0f);
        glLightf(id, GL_CONSTANT_ATTENUATION, c0);
        glLightf(id, GL_LINEAR_ATTENUATION, c1);
        glLightf(id, GL_QUADRATIC_ATTENUATION, c2);
        glEnable(id);
    }
}

// ---------- Estado de render: z-buffer, shade model, materiais, neblina
void setupRenderState(bool intro) {
    const LevelDef &L = curLevel();
    glEnable(GL_DEPTH_TEST);                                 // [P03]
    glShadeModel(GL_SMOOTH);                                 // [P04]
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    // brilho especular somado DEPOIS da textura (senao a textura o "apaga")
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    GLfloat mspec[] = {0.45f, 0.45f, 0.45f, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mspec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, L.shininess);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // [P05]

    if (intro) glDisable(GL_FOG);
    else {
        glEnable(GL_FOG);
        GLfloat fc[] = {L.fog[0], L.fog[1], L.fog[2], 1};
        glFogi(GL_FOG_MODE, GL_EXP2); glFogfv(GL_FOG_COLOR, fc); glFogf(GL_FOG_DENSITY, L.fogDensity);
    }
}
