#pragma once
/*
Fonemas (ASCII, estilo SAMPA):
  vogais a e E i o O u, nasais a~ e~ i~ o~ u~, semivogais j w j~ w~
  p b t d k g, tS dZ, f v s z S Z, m n J (nh), l L (lh), r (caro), R (carro)
  pausas: _ (vírgula), __ (ponto)
*/
#include <stddef.h>
#include <stdint.h>

#define PTBR_FONE_MAX 4

typedef struct {
    char fone[PTBR_FONE_MAX];
    uint8_t tonica;
    uint8_t fim_palavra;
} ptbr_fone_t;

/* texto UTF-8; devolve o número de fonemas */
int ptbr_g2p(const char *texto, ptbr_fone_t *out, int max);

/* ipa != 0 usa símbolos IPA */
void ptbr_g2p_formatar(const ptbr_fone_t *f, int n, int ipa, char *buf, size_t tam);

/* 0..999999999 */
void ptbr_numero_extenso(unsigned long v, char *buf, size_t tam);
