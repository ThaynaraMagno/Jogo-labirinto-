// ============================================================================
//  textures.cpp - [P05] Mapeamento de texturas
//  Se "stb_image.h" estiver na pasta E o arquivo existir, carrega a imagem;
//  senao gera uma textura procedural (8 tipos, uma por superficie de fase).
//  ATENCAO: STB_IMAGE_IMPLEMENTATION so pode aparecer em UM .cpp (este).
// ============================================================================
#include "textures.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cstring>

#if defined(__has_include)
#  if __has_include("stb_image.h")
#    define STB_IMAGE_IMPLEMENTATION
#    include "stb_image.h"
#    define HAS_STB 1
#  endif
#endif
#ifndef HAS_STB
#  define HAS_STB 0
#endif

static inline int cl(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static inline unsigned hash2(int a, int b) {
    unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}

// Gera textura procedural S x S (periodica => sem emendas ao repetir)
static void makeProcedural(int kind, std::vector<unsigned char> &img, int S) {
    img.assign(S * S * 3, 0);
    const float TP = 6.2831853f;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            int r = 0, g = 0, b = 0, n = rand() % 21 - 10;
            switch (kind) {
            case 0: {                                          // tijolo
                int row = y / 16, xo = (row % 2) ? 16 : 0;
                int bx = (x + xo) % 32, by = y % 16;
                int id = (int)(hash2(row, (x + xo) / 32) % 50) - 25;
                if (by < 2 || bx < 2) { r = g = b = 80 + n / 2; }
                else { int sh = (by > 12) ? -18 : 0;
                       r = 150 + id + n + sh; g = 66 + id / 2 + n / 2 + sh; b = 48 + id / 3 + n / 3 + sh; }
                break; }
            case 1: {                                          // piso de pedra
                int tx = x / 32, ty = y / 32;
                int id = (int)(hash2(tx, ty) % 30) - 15;
                if (x % 32 < 2 || y % 32 < 2) { r = g = b = 38; }
                else { int v = 95 + id + n; r = v + 4; g = v; b = v - 4;
                       if (hash2(x, y) % 400 == 0) { r -= 40; g -= 40; b -= 40; } }
                break; }
            case 2: {                                          // teto de pedra escura
                int v = 52 + n + (int)(6 * sinf(TP * 4 * x / S) * sinf(TP * 4 * y / S));
                r = v; g = v; b = v + 4; break; }
            case 3: {                                          // painel metalico
                int px = x % 64, py = y % 64;
                int d = std::min(std::min(px, py), std::min(63 - px, 63 - py));
                bool rivet = false;
                const int rc[4][2] = {{8,8},{55,8},{8,55},{55,55}};
                for (int i = 0; i < 4; i++) { int dx = px - rc[i][0], dy = py - rc[i][1]; if (dx*dx + dy*dy < 7) rivet = true; }
                if (d < 2) { r = 30; g = 34; b = 42; }
                else if (d < 4) { r = 112; g = 122; b = 138; }
                else if (rivet) { r = 140; g = 150; b = 160; }
                else if (py >= 29 && py < 33) { r = 30; g = 150 + n; b = 185 + n; }   // faixa ciano
                else { r = 92 + n / 2; g = 104 + n / 2; b = 124 + n / 2; }
                break; }
            case 4: {                                          // piso metalico (chapa)
                int v = 58 + n / 2;
                if (x % 32 < 1 || y % 32 < 1) v = 22;
                else if (((x + y) % 8) < 2) v += 16;
                r = v; g = v + 4; b = v + 10; break; }
            case 5: {                                          // teto metalico (placas)
                int px = x % 64, py = y % 64;
                int d = std::min(std::min(px, py), std::min(63 - px, 63 - py));
                int v = (d < 2) ? 30 : (d > 10 ? 100 : 82);
                r = v + n / 2; g = v + 6 + n / 2; b = v + 14 + n / 2; break; }
            case 6: {                                          // sebe (folhagem)
                float f1 = sinf(TP * 11 * x / S + 1.7f * sinf(TP * 3 * y / S));
                float f2 = sinf(TP * 13 * y / S + 1.3f * sinf(TP * 5 * x / S));
                float v = 0.5f + 0.25f * (f1 + f2);
                int leaf = (int)(62 + 95 * v) + n;
                r = (int)(leaf * 0.35f); g = leaf; b = (int)(leaf * 0.30f);
                if (hash2(x, y) % 30 == 0) { g += 25; r += 8; }
                break; }
            case 8: {                                          // orbe (espiral de energia)
                float v = 0.5f + 0.25f * (sinf(TP * 3 * x / S + 2.5f * sinf(TP * 2 * y / S))
                                        + sinf(TP * 4 * y / S + 2.0f * sinf(TP * 3 * x / S)));
                r = g = b = (int)(90 + 150 * v) + n / 2; break; }
            default: {                                         // grama
                int gg = 50 + (rand() % 40);
                if (hash2(x, y) % 17 == 0) gg += 30;
                r = (int)(gg * 0.45f); g = gg; b = (int)(gg * 0.25f); break; }
            }
            int i = (y * S + x) * 3;
            img[i] = cl(r); img[i + 1] = cl(g); img[i + 2] = cl(b);
        }
}

GLuint loadTexture(const char *file, int kind) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    bool ok = false;
#if HAS_STB
    int w, h, n;
    unsigned char *data = stbi_load(file, &w, &h, &n, 3);   // forca RGB
    if (data) {
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        ok = true;
        printf("[textura] %-22s carregada do ARQUIVO (stb_image, %dx%d)\n", file, w, h);
    }
#endif
    if (!ok) {
        printf("[textura] %-22s nao encontrada: usando textura PROCEDURAL\n", file);
        std::vector<unsigned char> img;
        makeProcedural(kind, img, 128);
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, 128, 128, GL_RGB, GL_UNSIGNED_BYTE, img.data());
    }
    return tex;
}

// Halo de luz: branco com alfa em gradiente radial (usado com blend aditivo)
GLuint makeGlowTexture() {
    const int S = 64;
    std::vector<unsigned char> img(S * S * 4);
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float dx = (x + 0.5f) / S * 2 - 1, dy = (y + 0.5f) / S * 2 - 1;
            float d2 = dx * dx + dy * dy;
            float a = d2 >= 1 ? 0.0f : expf(-d2 * 5.0f) * (1.0f - d2);
            int i = (y * S + x) * 4;
            img[i] = img[i + 1] = img[i + 2] = 255; img[i + 3] = (unsigned char)(a * 255);
        }
    GLuint tex; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, S, S, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.data());
    return tex;
}

// Grava uma textura procedural como .bmp (24 bits) - assim o jogo pode carregar
// tudo "de arquivo" via stb_image, e voce pode trocar por fotos/imagens suas.
// Uso: ./labirinto --export-textures
bool exportProceduralBMP(int kind, const char *file) {
    const int S = 128;
    std::vector<unsigned char> img;
    makeProcedural(kind, img, S);
    FILE *f = fopen(file, "wb");
    if (!f) return false;
    unsigned char hdr[54] = {'B', 'M'};
    unsigned size = 54 + S * S * 3, off = 54, dib = 40, isz = S * S * 3;
    int w = S, h = S; unsigned short pl = 1, bpp = 24;
    memcpy(hdr + 2, &size, 4); memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    memcpy(hdr + 26, &pl, 2); memcpy(hdr + 28, &bpp, 2); memcpy(hdr + 34, &isz, 4);
    fwrite(hdr, 1, 54, f);
    std::vector<unsigned char> row(S * 3);
    for (int y = S - 1; y >= 0; y--) {                 // BMP guarda de baixo p/ cima
        for (int x = 0; x < S; x++) {                  // RGB -> BGR
            row[x * 3 + 0] = img[(y * S + x) * 3 + 2];
            row[x * 3 + 1] = img[(y * S + x) * 3 + 1];
            row[x * 3 + 2] = img[(y * S + x) * 3 + 0];
        }
        fwrite(row.data(), 1, row.size(), f);
    }
    fclose(f);
    return true;
}
