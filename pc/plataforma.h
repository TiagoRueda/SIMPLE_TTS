#pragma once
/* Windows: waveOut. Linux: aplay. Outros: só grava WAV. */
#include <stddef.h>
#include <stdint.h>

void plataforma_iniciar(void);
char **plataforma_args_utf8(int argc, char **argv);
int plataforma_ler_linha(char *buf, size_t tam);  /* 1 linha, 0 vazia, -1 fim */
int plataforma_tocar(const int16_t *pcm, size_t n, int taxa_hz);
double plataforma_ms(void);
