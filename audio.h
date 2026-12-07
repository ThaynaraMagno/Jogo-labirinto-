// audio.h - efeitos sonoros sintetizados (sem arquivos .wav)
#ifndef AUDIO_H
#define AUDIO_H

enum Sfx { SFX_CLICK_ON, SFX_CLICK_OFF, SFX_KEY, SFX_WIN, SFX_LOSE, SFX_STEP, SFX_BEEP, SFX_COUNT };

void audioInit();                    // abre o dispositivo (se miniaudio.h existir)
void audioShutdown();
void audioPlay(Sfx s, float vol = 1.0f);
void audioSetGuard(float proximity); // 0 = longe .. 1 = encostando (batimentos + zumbido)
void audioSetLevel(int level);       // muda o som ambiente da fase
void audioToggleMute();
bool audioAvailable();
#endif
