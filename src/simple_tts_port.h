#pragma once
/* defina os três para usar outro alocador */
#include <stddef.h>

#ifndef SIMPLE_TTS_ALOCAR
#include <stdlib.h>
#define SIMPLE_TTS_ALOCAR(n)       malloc(n)
#define SIMPLE_TTS_REALOCAR(p, n)  realloc((p), (n))
#define SIMPLE_TTS_LIBERAR(p)      free(p)
#endif
