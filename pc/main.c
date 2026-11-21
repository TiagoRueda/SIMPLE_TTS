#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simple_tts.h"
#include "plataforma.h"

static ptbr_voz_cfg_t cfg = PTBR_VOZ_CFG_PADRAO;
static int16_t *ultimo;
static size_t ultimo_n;

static void le32(FILE *f, uint32_t v) { for (int i = 0; i < 4; i++) fputc((int)(v >> (8 * i)) & 0xFF, f); }
static void le16(FILE *f, uint16_t v) { fputc(v & 0xFF, f); fputc(v >> 8, f); }

static int salvar_wav(const char *nome, const int16_t *pcm, size_t n)
{
    FILE *f = fopen(nome, "wb");
    if (!f) return 0;
    uint32_t bytes = (uint32_t)(n * 2);
    fwrite("RIFF", 1, 4, f); le32(f, 36 + bytes); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); le32(f, 16); le16(f, 1); le16(f, 1);
    le32(f, PTBR_VOZ_TAXA); le32(f, PTBR_VOZ_TAXA * 2); le16(f, 2); le16(f, 16);
    fwrite("data", 1, 4, f); le32(f, bytes);
    for (size_t i = 0; i < n; i++) le16(f, (uint16_t)pcm[i]);
    return fclose(f) == 0;
}

static void mostrar_fonemas(const char *texto)
{
    static ptbr_fone_t f[2048];
    static char buf[16384];
    int n = ptbr_g2p(texto, f, 2048);
    ptbr_g2p_formatar(f, n, 1, buf, sizeof buf);
    printf("  ipa  : %s\n", buf);
    ptbr_g2p_formatar(f, n, 0, buf, sizeof buf);
    printf("  sampa: %s\n", buf);
}

static int falar(const char *texto, const char *arquivo)
{
    if (!*texto) { printf("  falta a frase\n"); return 0; }
    ptbr_voz_liberar(ultimo);
    double t0 = plataforma_ms();
    ultimo = ptbr_falar(texto, &cfg, &ultimo_n);
    double t1 = plataforma_ms();
    if (!ultimo || !ultimo_n) { printf("  nada para falar\n"); return 0; }
    printf("  %.1f s de áudio em %.0f ms\n", (double)ultimo_n / PTBR_VOZ_TAXA, t1 - t0);
    if (arquivo) {
        if (!salvar_wav(arquivo, ultimo, ultimo_n)) { printf("  não consegui gravar %s\n", arquivo); return 0; }
        printf("  gravado em %s\n", arquivo);
    } else if (!plataforma_tocar(ultimo, ultimo_n, PTBR_VOZ_TAXA)) {
        printf("  sem saída de som aqui; use /salvar arquivo.wav (ou -o no modo direto)\n");
    }
    return 1;
}

static void ajustes(void)
{
    printf("  tom %.0f Hz | velocidade %.2f | agudos %.2f\n", cfg.tom_hz, cfg.velocidade, cfg.agudos);
}

static int ajustar(float *campo, const char *arg, float min, float max)
{
    char *fim;
    float v = strtof(arg, &fim);
    if (fim == arg || v < min || v > max) {
        printf("  valor entre %g e %g\n", min, max);
        return 0;
    }
    *campo = v;
    return 1;
}

static void ajuda(void)
{
    printf("  <frase>            fala a frase\n"
           "  /fonemas <frase>   mostra os fonemas\n"
           "  /salvar <arq.wav>  grava a última fala em WAV\n"
           "  /tom <Hz>          tom da voz (60..300, padrão 110)\n"
           "  /velocidade <x>    0.5..2 (1 = normal)\n"
           "  /agudos <x>        realce de agudos 0..2 (padrão 0.2)\n"
           "  /ajustes           mostra os ajustes\n"
           "  /sair\n");
}

static void interativo(void)
{
    printf("simple_tts %s — português do Brasil, offline. /ajuda para os comandos.\n\n", SIMPLE_TTS_VERSAO);
    char linha[1024];
    for (;;) {
        printf("> ");
        fflush(stdout);
        int r = plataforma_ler_linha(linha, sizeof linha);
        if (r < 0) break;
        if (r == 0) continue;

        char *p = linha;
        while (*p == ' ') p++;
        if (*p != '/') { falar(p, NULL); continue; }

        char *arg = strchr(p, ' ');
        if (arg) { *arg++ = 0; while (*arg == ' ') arg++; } else arg = "";

        if (!strcmp(p, "/fonemas")) mostrar_fonemas(arg);
        else if (!strcmp(p, "/salvar")) {
            if (!ultimo) printf("  fale algo antes\n");
            else if (!*arg) printf("  falta o nome: /salvar fala.wav\n");
            else if (salvar_wav(arg, ultimo, ultimo_n)) printf("  gravado em %s\n", arg);
            else printf("  não consegui gravar %s\n", arg);
        }
        else if (!strcmp(p, "/tom")) { if (ajustar(&cfg.tom_hz, arg, 60, 300)) ajustes(); }
        else if (!strcmp(p, "/velocidade")) { if (ajustar(&cfg.velocidade, arg, 0.5f, 2.0f)) ajustes(); }
        else if (!strcmp(p, "/agudos")) { if (ajustar(&cfg.agudos, arg, 0, 2)) ajustes(); }
        else if (!strcmp(p, "/ajustes")) ajustes();
        else if (!strcmp(p, "/ajuda")) ajuda();
        else if (!strcmp(p, "/sair")) break;
        else { printf("  comando desconhecido: %s\n", p); ajuda(); }
    }
}

int main(int argc, char **argv)
{
    plataforma_iniciar();
    argv = plataforma_args_utf8(argc, argv);

    const char *arquivo = NULL;
    int fonemas = 0;
    char texto[4096] = "";
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        int tem_valor = i + 1 < argc;
        if (!strcmp(a, "-o") && tem_valor) arquivo = argv[++i];
        else if (!strcmp(a, "-t") && tem_valor) { if (!ajustar(&cfg.tom_hz, argv[++i], 60, 300)) return 2; }
        else if (!strcmp(a, "-v") && tem_valor) { if (!ajustar(&cfg.velocidade, argv[++i], 0.5f, 2.0f)) return 2; }
        else if (!strcmp(a, "-a") && tem_valor) { if (!ajustar(&cfg.agudos, argv[++i], 0, 2)) return 2; }
        else if (!strcmp(a, "-f")) fonemas = 1;
        else if (!strcmp(a, "-h") || !strcmp(a, "--help")) {
            printf("uso: simple_tts [-o saida.wav] [-t tom] [-v velocidade] [-a agudos] [-f] [frase]\n"
                   "     sem frase: modo interativo\n");
            return 0;
        } else {
            if (texto[0]) strncat(texto, " ", sizeof texto - strlen(texto) - 1);
            strncat(texto, a, sizeof texto - strlen(texto) - 1);
        }
    }

    if (!texto[0]) {
        interativo();
    } else {
        if (fonemas) mostrar_fonemas(texto);
        if (!falar(texto, arquivo)) return 1;
    }
    ptbr_voz_liberar(ultimo);
    return 0;
}
