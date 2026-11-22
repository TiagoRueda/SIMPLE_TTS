# SIMPLE_TTS

TTS para português do Brasil em C99, sem dependências. **~20 KB de código**, sem dicionário nem arquivo de voz.

Texto -> fonemas (regras de pronúncia) -> voz de formantes -> PCM 16 bits mono, 16 kHz.
A voz é robótica, mas inteligível.

Roda no PC e em microcontroladores como ESP32, RP2040, STM32 (F4/F7/H7), nRF52 e
qualquer outro com algumas dezenas de KB de RAM. Com FPU fica bem mais rápido.

```
src/     a biblioteca
pc/      terminal para testar no PC
tools/   validar_g2p: compara as regras com um dicionário de pronúncia
```

## PC

```powershell
.\compilar.ps1
.\build\simple_tts.exe
```

Ou direto com gcc:

```sh
gcc -O2 -Isrc src/*.c pc/*.c -lwinmm -lshell32 -o simple_tts.exe   # Windows
gcc -O2 -Isrc src/*.c pc/*.c -lm -o simple_tts                       # Linux (toca com aplay)
```

```
simple_tts                          modo interativo
simple_tts "Bom dia, tudo bem?"     fala e sai
simple_tts -o fala.wav "Bom dia"    grava WAV
simple_tts -t 150 -v 0.9 -a 0.5 -f "Olá"   tom, velocidade, agudos, mostra os fonemas
```

No modo interativo: `/fonemas`, `/salvar`, `/tom`, `/velocidade`, `/agudos`, `/ajustes`, `/ajuda`, `/sair`.

## Uso

```c
#include "simple_tts.h"

size_t n;
int16_t *pcm = ptbr_falar("São 15 horas e 30 minutos.", NULL, &n);
/* toca pcm[0..n) a 16 kHz */
ptbr_voz_liberar(pcm);
```

Sem memória para a fala inteira, use em blocos de 5 ms:

```c
static int saida(const int16_t *pcm, size_t n, void *ctx)
{
    /* I2S, DAC, PWM... */
    return 0;
}

ptbr_falar_blocos("Bom dia, tudo bem?", NULL, saida, NULL);
```

Ajustes: `ptbr_voz_cfg_t cfg = PTBR_VOZ_CFG_PADRAO;` e mude `tom_hz`, `velocidade`, `agudos`.

## Portar

Compile `src/ptbr_g2p.c` e `src/ptbr_voz.c` com `src/` no include e ligue com a libm.

Usa `malloc`; para outro alocador:

```
-DSIMPLE_TTS_ALOCAR=meu_malloc -DSIMPLE_TTS_REALOCAR=meu_realloc -DSIMPLE_TTS_LIBERAR=meu_free
```

RAM: ~12 a 24 KB por segundo de fala, mais 32 KB/s de áudio se usar `ptbr_falar`.

## Validar a pronúncia

`tools/validar_g2p.c` compara os fonemas gerados pelas regras com um dicionário de pronúncia.
Serve para medir o acerto e achar regras que faltam depois de mexer no `ptbr_g2p.c`.

```sh
gcc -O2 -Isrc src/ptbr_g2p.c tools/validar_g2p.c -o validar_g2p
validar_g2p < dicionario.txt
```

O dicionário é lido da entrada padrão, uma palavra por linha, com os fonemas separados por espaço:

```
casa	k a z a
carro	k a R u
tia	tS i a
```

Mostra a porcentagem de palavras iguais ao dicionário, a taxa de erro por fonema e as trocas
mais comuns (nosso -> dicionário) com exemplos. Só os sons entram na comparação, sem a tônica.

- `validar_g2p 50` mostra até 50 exemplos de palavras com erro (padrão 25);
- `validar_g2p 25 --estrito` conta também as diferenças de sotaque que normalmente são ignoradas
  ("r" antes de consoante escrito `R` no dicionário, "ou" falado como ditongo).

## Licença

MIT
