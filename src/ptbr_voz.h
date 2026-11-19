#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ptbr_g2p.h"

#define PTBR_VOZ_TAXA  16000   /* Hz, PCM 16 bits mono */
#define PTBR_VOZ_BLOCO 80      /* amostras por bloco (5 ms) */

typedef struct {
    float velocidade;   /* 1.0 = normal */
    float tom_hz;       /* 110 grave, 180 aguda */
    float agudos;       /* realce de agudos: 0 a 1 */
} ptbr_voz_cfg_t;

#define PTBR_VOZ_CFG_PADRAO { 1.0f, 110.0f, 0.2f }

/* cfg pode ser NULL */
int16_t *ptbr_falar(const char *texto, const ptbr_voz_cfg_t *cfg, size_t *n_amostras);
int16_t *ptbr_voz_sintetizar(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg, size_t *n_amostras);
void ptbr_voz_liberar(void *pcm);

/* em blocos; saida() != 0 interrompe */
typedef int (*ptbr_voz_saida_t)(const int16_t *pcm, size_t n, void *ctx);

size_t ptbr_falar_blocos(const char *texto, const ptbr_voz_cfg_t *cfg, ptbr_voz_saida_t saida, void *ctx);
size_t ptbr_voz_sintetizar_blocos(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg,
                                  ptbr_voz_saida_t saida, void *ctx);
