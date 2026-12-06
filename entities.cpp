// ============================================================================
//  entities.cpp - Bezier da camera [P06], guardas articulados [P02], itens,
//  geometria das lampadas, halos de luz (blend aditivo) e ceu estrelado.
// ============================================================================
#include "entities.h"
#include "maze.h"
#include <cstdlib>
#include <vector>

// ----------------------------------------------------------------------------
//  [P06] Curva de Bezier cubica (camera de intro)
//  B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t) t^2 P2 + t^3 P3
// ----------------------------------------------------------------------------
V3 bezier(V3 p0, V3 p1, V3 p2, V3 p3, float t) {
    float u = 1 - t;
    float b0 = u*u*u, b1 = 3*u*u*t, b2 = 3*u*t*t, b3 = t*t*t;
    V3 r = { b0*p0.x + b1*p1.x + b2*p2.x + b3*p3.x,
             b0*p0.y + b1*p1.y + b2*p2.y + b3*p3.y,
             b0*p0.z + b1*p1.z + b2*p2.z + b3*p3.z };
    return r;
}

// ----------------------------------------------------------------------------
//  Guarda: anda de celula em celula escolhendo direcoes aleatorias
// ----------------------------------------------------------------------------
void updateGuard(Guard &g, float dt) {
    float vx = g.tx - g.x, vz = g.tz - g.z, d = sqrtf(vx*vx + vz*vz);
    float step = curLevel().guardSpeed * dt;
    if (d > step) { g.x += vx / d * step; g.z += vz / d * step; g.dx = vx / d; g.dz = vz / d; return; }
    g.x = g.tx; g.z = g.tz;
    int cx = (int)g.x, cz = (int)g.z;
    const int dx[4] = {1, -1, 0, 0}, dz[4] = {0, 0, 1, -1};
    std::vector<int> opts;
    for (int k = 0; k < 4; k++) {
        if (isWall(cx + dx[k], cz + dz[k])) continue;
        if (dx[k] == -(int)lroundf(g.dx) && dz[k] == -(int)lroundf(g.dz)) continue; // nao volta
        opts.push_back(k);
    }
    if (opts.empty()) { g.tx = g.x - lroundf(g.dx); g.tz = g.z - lroundf(g.dz); }   // beco: volta
    else { int k = opts[rand() % opts.size()]; g.tx = cx + dx[k] + 0.5f; g.tz = cz + dz[k] + 0.5f; }
}

// ----------------------------------------------------------------------------
//  [P02] Robo-guarda articulado (hierarquia com push/pop)
// ----------------------------------------------------------------------------
static void drawBox(float sx, float sy, float sz) {
    glPushMatrix(); glScalef(sx, sy, sz); glutSolidCube(1.0); glPopMatrix();
}
void drawGuard(const Guard &g) {
    float swing = sinf(timeNow * 6.0f + g.x) * 35.0f;
    GLfloat noEm[] = {0, 0, 0, 1}, eyeEm[] = {1.0f, 0.1f, 0.1f, 1};
    glPushMatrix();
    glTranslatef(g.x, 0.0f, g.z);
    glRotatef(atan2f(g.dx, g.dz) * 180.0f / (float)M_PI, 0, 1, 0);
    glScalef(0.55f, 0.55f, 0.55f);                 // robo cabe no corredor
    glColor3f(0.55f, 0.57f, 0.62f);

    glPushMatrix();                                // corpo
      glTranslatef(0, 1.5f, 0); drawBox(0.9f, 1.0f, 0.5f);
      glPushMatrix();                              // cabeca
        glTranslatef(0, 0.85f, 0); drawBox(0.5f, 0.45f, 0.45f);
        glMaterialfv(GL_FRONT, GL_EMISSION, eyeEm); glColor3f(1, 0.1f, 0.1f);
        glPushMatrix(); glTranslatef(-0.12f, 0.03f, 0.23f); glutSolidSphere(0.06, 8, 8); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.12f, 0.03f, 0.23f); glutSolidSphere(0.06, 8, 8); glPopMatrix();
        glMaterialfv(GL_FRONT, GL_EMISSION, noEm); glColor3f(0.55f, 0.57f, 0.62f);
      glPopMatrix();
      for (int s = -1; s <= 1; s += 2) {           // bracos (ombro -> antebraco)
        glPushMatrix();
          glTranslatef(s * 0.6f, 0.35f, 0);
          glRotatef(-s * swing, 1, 0, 0);
          glTranslatef(0, -0.35f, 0); drawBox(0.2f, 0.7f, 0.2f);
          glTranslatef(0, -0.35f, 0);              // cotovelo
          glRotatef(-25, 1, 0, 0);
          glTranslatef(0, -0.3f, 0); drawBox(0.18f, 0.6f, 0.18f);
        glPopMatrix();
      }
    glPopMatrix();
    for (int s = -1; s <= 1; s += 2) {             // pernas
      glPushMatrix();
        glTranslatef(s * 0.25f, 1.0f, 0);
        glRotatef(s * swing, 1, 0, 0);
        glTranslatef(0, -0.5f, 0); drawBox(0.25f, 1.0f, 0.25f);
      glPopMatrix();
    }
    glPopMatrix();
}

// ----------------------------------------------------------------------------
//  Itens
// ----------------------------------------------------------------------------
void drawKeys() {
    GLfloat gold[] = {1.0f, 0.8f, 0.1f, 1}, noEm[] = {0, 0, 0, 1}, em[] = {0.5f, 0.4f, 0.0f, 1};
    for (int i = 0; i < numKeys; i++) {
        if (keys[i].got) continue;
        glPushMatrix();
        glTranslatef(keys[i].x, 0.5f + 0.08f * sinf(timeNow * 3 + i), keys[i].z);
        glRotatef(timeNow * 90.0f, 0, 1, 0);
        glColor3fv(gold);
        glMaterialfv(GL_FRONT, GL_EMISSION, em);   // brilha mesmo no escuro
        glutSolidTorus(0.03, 0.10, 8, 16);
        glTranslatef(0, -0.16f, 0); drawBox(0.04f, 0.25f, 0.04f);
        glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
        glPopMatrix();
    }
}
// [P05] A saida e uma ESFERA texturizada: gluQuadricTexture gera as coordenadas
// de textura automaticamente (como no exercicio da Pratica 05).
void drawExit() {
    static GLUquadric *quad = NULL;
    if (!quad) { quad = gluNewQuadric(); gluQuadricTexture(quad, GL_TRUE); gluQuadricNormals(quad, GLU_SMOOTH); }
    bool open = (keysGot == numKeys);
    GLfloat em[] = {open ? 0.0f : 0.5f, open ? 0.6f : 0.0f, 0.0f, 1}, noEm[] = {0, 0, 0, 1};
    glPushMatrix();
    glTranslatef(exitX, 0.55f, exitZ);
    glRotatef(-90, 1, 0, 0);                        // polos da esfera na vertical
    glRotatef(timeNow * 60.0f, 0, 0, 1);            // gira em torno do proprio eixo
    glColor3f(open ? 0.15f : 0.95f, open ? 1.0f : 0.15f, 0.15f);
    glMaterialfv(GL_FRONT, GL_EMISSION, em);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texOrb);
    gluSphere(quad, 0.24, 28, 20);
    glDisable(GL_TEXTURE_2D);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
    glPopMatrix();
}

// ----------------------------------------------------------------------------
//  Lampadas: geometria que "brilha" (material emissivo, nao depende de luz)
// ----------------------------------------------------------------------------
void drawLamps() {
    GLfloat noEm[] = {0, 0, 0, 1};
    for (int i = 0; i < numLamps; i++) {
        const Lamp &l = lamps[i];
        float k = l.k * worldFade;
        GLfloat em[] = {l.r * k, l.g * k, l.b * k, 1};
        glPushMatrix();
        switch (l.style) {
        case LS_TORCH:
            glColor3f(0.25f, 0.16f, 0.09f);                       // cabo de madeira
            glPushMatrix(); glTranslatef(l.x + l.wdx * 0.05f, 0.86f, l.z + l.wdz * 0.05f);
              drawBox(0.07f, 0.36f, 0.07f); glPopMatrix();
            glColor3f(0.12f, 0.12f, 0.12f);                       // aro de ferro
            glPushMatrix(); glTranslatef(l.x, 1.0f, l.z); glScalef(1, 0.6f, 1);
              glutSolidTorus(0.015, 0.05, 6, 10); glPopMatrix();
            glColor3f(1.0f, 0.6f, 0.2f);
            glMaterialfv(GL_FRONT, GL_EMISSION, em);              // chama
            glTranslatef(l.x, 1.03f + 0.02f * k, l.z); glScalef(1, 1.7f, 1);
            glutSolidSphere(0.042f * (0.75f + 0.5f * k), 10, 8);
            break;
        case LS_NEON:
            glColor3f(0.9f, 0.9f, 0.9f);
            glMaterialfv(GL_FRONT, GL_EMISSION, em);              // tubo de neon
            glTranslatef(l.x, WALL_H - 0.03f, l.z); drawBox(0.55f, 0.04f, 0.10f);
            break;
        case LS_ALARM:
            glColor3f(0.9f, 0.1f, 0.1f);
            glMaterialfv(GL_FRONT, GL_EMISSION, em);              // farol de emergencia
            glTranslatef(l.x, WALL_H - 0.07f, l.z); glutSolidSphere(0.09, 12, 10);
            break;
        default:                                                  // vaga-lume
            glColor3f(0.9f, 1.0f, 0.4f);
            glMaterialfv(GL_FRONT, GL_EMISSION, em);
            glTranslatef(l.x, l.y, l.z); glutSolidSphere(0.022, 8, 6);
            break;
        }
        glMaterialfv(GL_FRONT, GL_EMISSION, noEm);
        glPopMatrix();
    }
}

// ----------------------------------------------------------------------------
//  Halos (glow): quads sempre voltados para a camera, com textura radial e
//  blend ADITIVO. Simulam o "brilho" ao redor das fontes de luz.
// ----------------------------------------------------------------------------
static float camR[3], camU[3];
static void grabCameraAxes() {
    float m[16]; glGetFloatv(GL_MODELVIEW_MATRIX, m);
    camR[0] = m[0]; camR[1] = m[4]; camR[2] = m[8];
    camU[0] = m[1]; camU[1] = m[5]; camU[2] = m[9];
}
static void glowQuad(float x, float y, float z, float s, float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x - (camR[0] + camU[0]) * s, y - (camR[1] + camU[1]) * s, z - (camR[2] + camU[2]) * s);
    glTexCoord2f(1, 0); glVertex3f(x + (camR[0] - camU[0]) * s, y + (camR[1] - camU[1]) * s, z + (camR[2] - camU[2]) * s);
    glTexCoord2f(1, 1); glVertex3f(x + (camR[0] + camU[0]) * s, y + (camR[1] + camU[1]) * s, z + (camR[2] + camU[2]) * s);
    glTexCoord2f(0, 1); glVertex3f(x - (camR[0] - camU[0]) * s, y - (camR[1] - camU[1]) * s, z - (camR[2] - camU[2]) * s);
    glEnd();
}
static void beginGlow() {
    glDisable(GL_LIGHTING); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texGlow);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
}
static void endGlow() {
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}

void drawGlows() {
    grabCameraAxes();
    beginGlow();
    for (int i = 0; i < numLamps; i++) {
        const Lamp &l = lamps[i];
        float k = l.k * worldFade;
        switch (l.style) {
            case LS_TORCH:   glowQuad(l.x, 1.05f, l.z, 0.42f, l.r, l.g, l.b, 0.85f * k); break;
            case LS_NEON:    glowQuad(l.x, l.y + 0.05f, l.z, 0.60f, l.r, l.g, l.b, 0.55f * k); break;
            case LS_ALARM:   glowQuad(l.x, l.y, l.z, 0.80f, l.r, l.g, l.b, 0.80f * k); break;
            default:         glowQuad(l.x, l.y, l.z, 0.26f, l.r, l.g, l.b, 0.95f * k); break;
        }
    }
    for (int i = 0; i < numKeys; i++)                              // brilho dourado das chaves
        if (!keys[i].got) glowQuad(keys[i].x, 0.5f + 0.08f * sinf(timeNow * 3 + i), keys[i].z,
                                   0.30f, 1.0f, 0.8f, 0.2f, 0.7f * worldFade);
    bool open = (keysGot == numKeys);                              // brilho da saida
    glowQuad(exitX, 0.6f, exitZ, 0.9f, open ? 0.1f : 1.0f, open ? 1.0f : 0.1f, 0.1f,
             (0.55f + 0.15f * sinf(timeNow * 3)) * worldFade);
    for (int i = 0; i < numGuards; i++) {                          // olhos vermelhos
        const Guard &g = guards[i];
        for (int s = -1; s <= 1; s += 2)
            glowQuad(g.x + g.dx * 0.127f + s * g.dz * 0.066f, 1.29f, g.z + g.dz * 0.127f - s * g.dx * 0.066f,
                     0.10f, 1.0f, 0.1f, 0.1f, 0.95f);
    }
    endGlow();
}

// ----------------------------------------------------------------------------
//  Ceu da fase 3: estrelas piscando e lua (modelview so com rotacao)
// ----------------------------------------------------------------------------
void drawSky() {
    static std::vector<V3> stars;
    if (stars.empty())
        for (int i = 0; i < 450; i++) {
            float a = (rand() / (float)RAND_MAX) * 6.2832f, y = 0.05f + 0.95f * (rand() / (float)RAND_MAX);
            float r = sqrtf(1 - y * y);
            V3 s = {60 * r * cosf(a), 60 * y, 60 * r * sinf(a)}; stars.push_back(s);
        }
    glDisable(GL_LIGHTING); glDisable(GL_FOG); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (size_t i = 0; i < stars.size(); i++) {
        float tw = 0.45f + 0.45f * sinf(timeNow * (0.8f + (i % 5) * 0.35f) + i);
        glColor3f(tw, tw, tw * 1.1f);
        glVertex3f(stars[i].x, stars[i].y, stars[i].z);
    }
    glEnd();
    grabCameraAxes();
    float len = sqrtf(MOON_DIR[0]*MOON_DIR[0] + MOON_DIR[1]*MOON_DIR[1] + MOON_DIR[2]*MOON_DIR[2]);
    float mx = MOON_DIR[0] / len * 55, my = MOON_DIR[1] / len * 55, mz = MOON_DIR[2] / len * 55;
    beginGlow();
    glowQuad(mx, my, mz, 14.0f, 0.35f, 0.45f, 0.9f, 0.55f);       // halo
    glowQuad(mx, my, mz, 6.0f, 0.75f, 0.85f, 1.0f, 0.9f);
    glowQuad(mx, my, mz, 3.2f, 1.0f, 1.0f, 1.0f, 1.0f);            // disco
    endGlow();
    glEnable(GL_DEPTH_TEST);
}
