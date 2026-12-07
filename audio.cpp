// ============================================================================
//  audio.cpp - Sons do jogo (miniaudio + sintese em codigo)
//
//  Todos os sons sao GERADOS por formulas (senos, ruido, envelopes) na
//  inicializacao: nao ha arquivos de audio. Se "miniaudio.h" nao estiver na
//  pasta, este modulo vira "mudo" e o jogo funciona normalmente.
//
//   - clique da lanterna (ligar/desligar), pegar chave, vitoria, derrota
//   - passos, bipe de bateria fraca
//   - GUARDA PERTO: batimentos cardiacos + zumbido que crescem com a
//     proximidade (audioSetGuard)
//   - ambiente diferente em cada fase
// ============================================================================
#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>

#if defined(__has_include)
#  if __has_include("miniaudio.h")
#    define MA_NO_DECODING
#    define MA_NO_ENCODING
#    define MA_NO_GENERATION
#    define MA_NO_RESOURCE_MANAGER
#    define MA_NO_NODE_GRAPH
#    define MA_NO_ENGINE
#    define MINIAUDIO_IMPLEMENTATION
#    include "miniaudio.h"
#    define HAS_MA 1
#  endif
#endif
#ifndef HAS_MA
#  define HAS_MA 0
#endif

#if HAS_MA
#include <mutex>
#include <atomic>

static const int RATE = 44100;
static const double TP = 6.283185307179586;
static std::vector<float> bufs[SFX_COUNT];
static std::vector<float> heartBuf;

struct Voice { const std::vector<float> *buf; size_t pos; float vol; bool active; };
static Voice voices[24];
static std::mutex mtx;
static std::atomic<float> guardProx(0.0f);
static std::atomic<int>   curLvl(0);
static std::atomic<bool>  muted(false);
static ma_device  device;
static ma_context context;
static bool haveContext = false, haveDevice = false, realDevice = true;

static float frnd() { return rand() / (float)RAND_MAX * 2.0f - 1.0f; }

// soma um "sino" (seno + harmonicos) com decaimento exponencial
static void addTone(std::vector<float> &b, float start, float dur, float f, float amp, float decay) {
    size_t s0 = (size_t)(start * RATE), n = (size_t)(dur * RATE);
    if (b.size() < s0 + n) b.resize(s0 + n, 0.0f);
    for (size_t i = 0; i < n; i++) {
        double t = (double)i / RATE;
        float env = expf(-decay * (float)t) * (t * 300 < 1 ? (float)(t * 300) : 1.0f);
        b[s0 + i] += amp * env * (float)(sin(TP * f * t) + 0.3 * sin(TP * 2 * f * t) + 0.1 * sin(TP * 3 * f * t));
    }
}

static void genSounds() {
    // clique da lanterna: estalo de ruido + "tec" metalico
    for (int k = 0; k < 2; k++) {
        std::vector<float> &b = bufs[k == 0 ? SFX_CLICK_ON : SFX_CLICK_OFF];
        float f = (k == 0) ? 2300.0f : 1200.0f;
        b.assign((size_t)(RATE * 0.10), 0.0f);
        for (size_t i = 0; i < b.size(); i++) {
            double t = (double)i / RATE;
            b[i] = (float)(0.5 * frnd() * exp(-t * 90) + 0.35 * sin(TP * f * t) * exp(-t * 130)
                         + 0.30 * sin(TP * 130 * t) * exp(-t * 60));
        }
    }
    // chave: arpejo de sinos agudos
    addTone(bufs[SFX_KEY], 0.00f, 0.8f,  988.0f, 0.30f, 3.5f);
    addTone(bufs[SFX_KEY], 0.09f, 0.8f, 1319.0f, 0.30f, 3.5f);
    addTone(bufs[SFX_KEY], 0.18f, 0.9f, 1760.0f, 0.30f, 3.0f);
    // vitoria: acorde ascendente
    addTone(bufs[SFX_WIN], 0.00f, 1.0f,  523.0f, 0.28f, 2.8f);
    addTone(bufs[SFX_WIN], 0.16f, 1.0f,  659.0f, 0.28f, 2.8f);
    addTone(bufs[SFX_WIN], 0.32f, 1.0f,  784.0f, 0.28f, 2.8f);
    addTone(bufs[SFX_WIN], 0.48f, 1.4f, 1047.0f, 0.30f, 2.2f);
    // derrota: tom grave descendente + ruido
    { std::vector<float> &b = bufs[SFX_LOSE]; b.assign((size_t)(RATE * 2.0), 0.0f);
      double ph = 0;
      for (size_t i = 0; i < b.size(); i++) {
        double t = (double)i / RATE, f = 40 + 200 * exp(-t * 1.7);
        ph += TP * f / RATE;
        b[i] = (float)((sin(ph) + 0.4 * sin(2 * ph)) * 0.45 * exp(-t * 1.1) + 0.08 * frnd() * exp(-t * 2.5)); } }
    // passo: baque grave + ruido filtrado
    { std::vector<float> &b = bufs[SFX_STEP]; b.assign((size_t)(RATE * 0.16), 0.0f);
      float lp = 0;
      for (size_t i = 0; i < b.size(); i++) {
        double t = (double)i / RATE; lp += 0.18f * (frnd() - lp);
        b[i] = (float)(lp * 2.2 * exp(-t * 32) + 0.45 * sin(TP * 72 * t) * exp(-t * 28)); } }
    // bipe de bateria fraca
    { std::vector<float> &b = bufs[SFX_BEEP]; b.assign((size_t)(RATE * 0.12), 0.0f);
      for (size_t i = 0; i < b.size(); i++) {
        double t = (double)i / RATE;
        float e = (float)fmin(1.0, fmin(t * 500, (0.12 - t) * 500));
        b[i] = 0.30f * e * (float)sin(TP * 1500 * t); } }
    // batimento cardiaco "lub-dub"
    addTone(heartBuf, 0.00f, 0.22f, 55.0f, 0.95f, 24.0f);
    addTone(heartBuf, 0.19f, 0.22f, 46.0f, 0.65f, 26.0f);
}

static inline void startVoice(const std::vector<float> *b, float vol) {   // mutex ja travado
    for (int i = 0; i < 24; i++)
        if (!voices[i].active) { voices[i].buf = b; voices[i].pos = 0; voices[i].vol = vol; voices[i].active = true; return; }
}

static double tAmb = 0, humPh1 = 0, humPh2 = 0, ambLp = 0, heartTimer = 0;

static void dataCallback(ma_device *, void *out, const void *, ma_uint32 frames) {
    float *o = (float *)out;
    float prox = guardProx.load();
    int lvl = curLvl.load();
    float master = muted.load() ? 0.0f : 0.85f;
    std::lock_guard<std::mutex> lk(mtx);
    for (ma_uint32 i = 0; i < frames; i++) {
        float s = 0.0f;
        for (int v = 0; v < 24; v++) if (voices[v].active) {
            s += (*voices[v].buf)[voices[v].pos] * voices[v].vol;
            if (++voices[v].pos >= voices[v].buf->size()) voices[v].active = false;
        }
        // guarda por perto: batimentos mais rapidos e fortes + zumbido grave
        if (prox > 0.03f) {
            heartTimer -= 1.0 / RATE;
            if (heartTimer <= 0) { startVoice(&heartBuf, 0.25f + 0.9f * prox); heartTimer = 60.0 / (55 + 120 * prox); }
            humPh1 += TP * 62.0 / RATE; humPh2 += TP * 93.5 / RATE;
            float trem = 0.6f + 0.4f * (float)sin(TP * (2.0 + 4 * prox) * tAmb);
            s += (float)(sin(humPh1) * 0.6 + sin(humPh2) * 0.3) * trem * prox * prox * 0.30f;
        } else heartTimer = 0;
        // ambiente da fase (bem baixo)
        tAmb += 1.0 / RATE;
        float amb = 0;
        if (lvl == 0) {                                   // catacumbas: drone grave
            amb = (float)(sin(TP * 55.0 * tAmb) * 0.5 + sin(TP * 55.6 * tAmb) * 0.5 + 0.3 * sin(TP * 110.3 * tAmb)) * 0.05f;
        } else if (lvl == 1) {                            // laboratorio: zumbido eletrico
            float trem = 0.8f + 0.2f * (float)sin(TP * 0.3 * tAmb);
            amb = (float)(sin(TP * 100.0 * tAmb) * 0.5 + sin(TP * 200.2 * tAmb) * 0.25 + sin(TP * 50.0 * tAmb) * 0.3) * 0.045f * trem;
        } else {                                          // jardim: vento + grilos
            ambLp += 0.02 * (frnd() - ambLp);
            float wind = (float)ambLp * (0.5f + 0.5f * (float)sin(TP * 0.11 * tAmb)) * 0.55f;
            double ph = fmod(tAmb * 3.0, 1.0);
            float gate = ph < 0.35 ? (0.5f + 0.5f * (float)sin(TP * 32 * tAmb)) : 0.0f;
            amb = wind + (float)sin(TP * 4300 * tAmb) * gate * 0.012f;
        }
        s += amb;
        s = tanhf(s * master);                            // limitador suave
        o[2 * i] = o[2 * i + 1] = s;
    }
}
#endif  // HAS_MA

// ----------------------------------------------------------------------------
void audioInit() {
#if HAS_MA
    genSounds();
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate = RATE;
    cfg.dataCallback = dataCallback;
    if (ma_device_init(NULL, &cfg, &device) == MA_SUCCESS) {
        haveDevice = true;
    } else {                                              // sem placa de som: backend "nulo"
        ma_backend nb[] = {ma_backend_null};
        if (ma_context_init(nb, 1, NULL, &context) == MA_SUCCESS) {
            haveContext = true;
            if (ma_device_init(&context, &cfg, &device) == MA_SUCCESS) { haveDevice = true; realDevice = false; }
        }
    }
    if (haveDevice && ma_device_start(&device) != MA_SUCCESS) { ma_device_uninit(&device); haveDevice = false; }
    if (!haveDevice || !realDevice) printf("[audio] nenhum dispositivo de som: jogo sem audio.\n");
    else printf("[audio] ok.\n");
    atexit(audioShutdown);
#else
    printf("[audio] miniaudio.h nao encontrado: jogo sem som.\n");
#endif
}

void audioShutdown() {
#if HAS_MA
    if (haveDevice) { ma_device_uninit(&device); haveDevice = false; }
    if (haveContext) { ma_context_uninit(&context); haveContext = false; }
#endif
}

void audioPlay(Sfx s, float vol) {
#if HAS_MA
    if (!haveDevice || s < 0 || s >= SFX_COUNT) return;
    std::lock_guard<std::mutex> lk(mtx);
    startVoice(&bufs[s], vol);
#else
    (void)s; (void)vol;
#endif
}
void audioSetGuard(float p) {
#if HAS_MA
    guardProx.store(p < 0 ? 0 : (p > 1 ? 1 : p));
#else
    (void)p;
#endif
}
void audioSetLevel(int l) {
#if HAS_MA
    curLvl.store(l);
#else
    (void)l;
#endif
}
void audioToggleMute() {
#if HAS_MA
    muted.store(!muted.load());
#endif
}
bool audioAvailable() {
#if HAS_MA
    return haveDevice && realDevice;
#else
    return false;
#endif
}
