/* síntese por formantes, quadros de 5 ms */
#include "ptbr_voz.h"

#include <math.h>
#include "simple_tts_port.h"
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265f
#define QUADRO_MS 5
#define AMOSTRAS_QUADRO (PTBR_VOZ_TAXA * QUADRO_MS / 1000)

#define GANHO_VOZ   40.0f
#define GANHO_ASP   1.0f
#define GANHO_FRIC  0.9f
#define GANHO_BYP   3.0f

enum { T_VOGAL, T_SEMI, T_LIQ, T_TEPE, T_NASAL, T_FRIC, T_FRICV, T_OCL, T_OCLV, T_AFR, T_AFRV, T_ASP };

typedef struct {
    const char *nome;
    uint8_t tipo, nasal;
    uint16_t dur;
    int16_t f1, f2, f3;
    float af;
    int16_t ff, fbw;
    float ab;
    int16_t zero_nasal;
} fone_def_t;

static const fone_def_t FONES[] = {
    /* nome tipo     nas dur  F1   F2    F3    AF    FF    FBW   AB    ZN */
    { "a",  T_VOGAL, 0,  85, 700, 1220, 2600 },
    { "E",  T_VOGAL, 0,  85, 560, 1800, 2500 },
    { "e",  T_VOGAL, 0,  80, 420, 2000, 2600 },
    { "i",  T_VOGAL, 0,  75, 290, 2250, 2950 },
    { "O",  T_VOGAL, 0,  85, 570,  900, 2450 },
    { "o",  T_VOGAL, 0,  80, 430,  820, 2400 },
    { "u",  T_VOGAL, 0,  75, 310,  760, 2300 },
    { "a~", T_VOGAL, 1, 100, 560, 1350, 2550, 0, 0, 0, 0, 450 },
    { "e~", T_VOGAL, 1,  95, 400, 1950, 2600, 0, 0, 0, 0, 450 },
    { "i~", T_VOGAL, 1,  90, 290, 2200, 2950, 0, 0, 0, 0, 450 },
    { "o~", T_VOGAL, 1,  95, 420,  850, 2400, 0, 0, 0, 0, 450 },
    { "u~", T_VOGAL, 1,  90, 310,  800, 2300, 0, 0, 0, 0, 450 },
    { "j",  T_SEMI,  0,  45, 280, 2150, 2900 },
    { "w",  T_SEMI,  0,  45, 320,  680, 2300 },
    { "j~", T_SEMI,  1,  50, 280, 2150, 2900, 0, 0, 0, 0, 450 },
    { "w~", T_SEMI,  1,  50, 320,  700, 2300, 0, 0, 0, 0, 450 },
    { "l",  T_LIQ,   0,  55, 380, 1250, 2700 },
    { "L",  T_LIQ,   0,  70, 300, 2050, 2800 },
    { "r",  T_TEPE,  0,  30, 420, 1450, 2500 },
    { "R",  T_ASP,   0,  65,   0,    0,    0, 0.10f, 1300, 700, 0 },
    { "m",  T_NASAL, 1,  65, 260, 1100, 2300, 0, 0, 0, 0, 750 },
    { "n",  T_NASAL, 1,  65, 260, 1650, 2600, 0, 0, 0, 0, 1450 },
    { "J",  T_NASAL, 1,  75, 260, 2050, 2750, 0, 0, 0, 0, 1800 },
    { "f",  T_FRIC,  0,  75, 250, 1000, 2300, 0.12f, 7000, 3500, 0.04f },
    { "v",  T_FRICV, 0,  60, 250, 1000, 2300, 0.08f, 7000, 3500, 0.03f },
    /* s e z: a fricção estava quase no nível da vogal (s a só 2 dB do a) e, quase toda em
       agudo, virava chiado no alto-falante pequeno. Agora uns 8 dB abaixo, como o ch, e com
       menos ruído sem filtro (o bypass é chiado de banda larga). */
    { "s",  T_FRIC,  0, 100, 250, 1700, 2600, 0.32f, 5000, 1200, 0.02f },
    { "z",  T_FRICV, 0,  80, 250, 1700, 2600, 0.22f, 5000, 1200, 0.012f },
    { "S",  T_FRIC,  0, 105, 250, 2000, 2700, 1.00f, 2700,  900, 0.00f },
    { "Z",  T_FRICV, 0,  85, 250, 2000, 2700, 0.50f, 2700,  900, 0.00f },
    { "p",  T_OCL,   0,  85, 250,  900, 2200, 0.25f, 1500, 2000, 0.06f },
    { "b",  T_OCLV,  0,  65, 250,  900, 2200, 0.18f, 1500, 2000, 0.04f },
    { "t",  T_OCL,   0,  85, 250, 1700, 2600, 0.80f, 4000, 1500, 0.10f },
    { "d",  T_OCLV,  0,  65, 250, 1700, 2600, 0.60f, 4000, 1500, 0.05f },
    { "k",  T_OCL,   0,  90, 250, 1900, 2500, 0.80f, 2000,  700, 0.05f },
    { "g",  T_OCLV,  0,  70, 250, 1900, 2500, 0.60f, 2000,  700, 0.00f },
    { "tS", T_AFR,   0, 115, 250, 2000, 2700, 0.80f, 2700,  900, 0.00f },
    { "dZ", T_AFRV,  0, 100, 250, 2000, 2700, 0.50f, 2700,  900, 0.00f },
};
#define N_FONES (int)(sizeof FONES / sizeof FONES[0])

static const fone_def_t *achar(const char *nome)
{
    for (int i = 0; i < N_FONES; i++)
        if (strcmp(FONES[i].nome, nome) == 0) return &FONES[i];
    return NULL;
}

static int soante(const fone_def_t *d)
{
    return d && (d->tipo == T_VOGAL || d->tipo == T_SEMI || d->tipo == T_LIQ || d->tipo == T_NASAL);
}

enum { P_F0, P_F1, P_F2, P_F3, P_B1, P_B2, P_B3, P_ZN, P_AV, P_AH, P_AF, P_FF, P_FBW, P_AB, P_N };

typedef struct {
    float *p[P_N];
    int n, cap;
} quadros_t;

static int quadros_crescer(quadros_t *q, int mais)
{
    if (q->n + mais <= q->cap) return 1;
    int cap = (q->n + mais) * 2;
    for (int k = 0; k < P_N; k++) {
        float *x = SIMPLE_TTS_REALOCAR(q->p[k], (size_t)cap * sizeof(float));
        if (!x) return 0;
        q->p[k] = x;
    }
    q->cap = cap;
    return 1;
}

/* média móvel triangular */
static void suavizar(float *v, int n, int r)
{
    if (r <= 0 || n <= 1) return;
    float *t = SIMPLE_TTS_ALOCAR((size_t)n * sizeof(float));
    if (!t) return;
    for (int i = 0; i < n; i++) {
        float soma = 0, peso = 0;
        for (int k = -r; k <= r; k++) {
            int j = i + k;
            if (j < 0) j = 0;
            if (j >= n) j = n - 1;
            float w = (float)(r + 1 - abs(k));
            soma += v[j] * w;
            peso += w;
        }
        t[i] = soma / peso;
    }
    memcpy(v, t, (size_t)n * sizeof(float));
    SIMPLE_TTS_LIBERAR(t);
}

static const fone_def_t *vizinho_soante(const ptbr_fone_t *f, int n, int i)
{
    for (int k = i + 1; k < n && f[k].fone[0] != '_'; k++) {
        const fone_def_t *d = achar(f[k].fone);
        if (soante(d)) return d;
    }
    for (int k = i - 1; k >= 0 && f[k].fone[0] != '_'; k--) {
        const fone_def_t *d = achar(f[k].fone);
        if (soante(d)) return d;
    }
    return achar("a");
}

static int montar_quadros(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg, quadros_t *q)
{
    float vel = cfg->velocidade > 0.3f ? cfg->velocidade : 1.0f;
    float silencio[P_N] = { 0, 500, 1500, 2500, 80, 120, 160, 0, 0, 0, 0, 3000, 1000, 0 };

    if (!quadros_crescer(q, 10)) return 0;
    for (int j = 0; j < 10; j++, q->n++)
        for (int k = 0; k < P_N; k++) q->p[k][q->n] = silencio[k];

    for (int i = 0; i < n; i++) {
        if (f[i].fone[0] == '_') {
            int nq = (f[i].fone[1] ? 380 : 160) / QUADRO_MS;
            if (!quadros_crescer(q, nq)) return 0;
            for (int j = 0; j < nq; j++, q->n++)
                for (int k = 0; k < P_N; k++) q->p[k][q->n] = (k >= P_F1 && k <= P_F3) ? q->p[k][q->n - 1] : silencio[k];
            continue;
        }
        const fone_def_t *d = achar(f[i].fone);
        if (!d) continue;

        float dur = d->dur;
        if (d->tipo == T_VOGAL && f[i].tonica) dur *= 1.45f;
        int antes_pausa = (i + 1 >= n) || f[i + 1].fone[0] == '_' ||
                          (i + 2 < n && f[i + 2].fone[0] == '_' && !soante(achar(f[i + 1].fone)));
        if (antes_pausa && (d->tipo == T_VOGAL || d->tipo == T_SEMI)) dur *= 1.35f;
        dur /= vel;
        int nq = (int)(dur / QUADRO_MS + 0.5f);
        if (nq < 2) nq = 2;

        const fone_def_t *viz = vizinho_soante(f, n, i);
        if (!quadros_crescer(q, nq)) return 0;
        for (int j = 0; j < nq; j++, q->n++) {
            float pos = (j + 0.5f) / nq;
            float v[P_N];
            memcpy(v, silencio, sizeof v);
            v[P_F1] = d->f1; v[P_F2] = d->f2; v[P_F3] = d->f3;
            v[P_B1] = d->nasal ? 100 : 70;
            v[P_B2] = d->nasal ? 150 : 100;
            v[P_B3] = 150;
            v[P_ZN] = d->zero_nasal;
            if (d->ff) { v[P_FF] = d->ff; v[P_FBW] = d->fbw; }

            switch (d->tipo) {
            case T_VOGAL: v[P_AV] = 1.0f; break;
            case T_SEMI:  v[P_AV] = 0.85f; break;
            case T_LIQ:   v[P_AV] = 0.75f; break;
            case T_TEPE:  v[P_AV] = (pos > 0.25f && pos < 0.75f) ? 0.3f : 0.7f; break;
            case T_NASAL: v[P_AV] = 0.6f; break;
            case T_FRIC:  v[P_AF] = d->af; v[P_AB] = d->ab; break;
            case T_FRICV: v[P_AV] = 0.35f; v[P_AF] = d->af; v[P_AB] = d->ab; break;
            case T_ASP:
                v[P_F1] = viz->f1; v[P_F2] = viz->f2; v[P_F3] = viz->f3;
                v[P_AH] = 0.30f; v[P_AF] = d->af;
                break;
            case T_OCL:
            case T_OCLV: {
                int sonora = d->tipo == T_OCLV;
                if (pos < 0.7f) {
                    v[P_AV] = sonora ? 0.12f : 0.0f;
                } else if (pos < 0.82f) {
                    v[P_AF] = d->af * 1.2f; v[P_AB] = d->ab * 1.2f;
                    v[P_AV] = sonora ? 0.3f : 0.0f;
                } else if (!sonora) {
                    v[P_F1] = viz->f1; v[P_F2] = viz->f2; v[P_F3] = viz->f3;
                    v[P_AH] = 0.10f;
                } else {
                    v[P_AV] = 0.5f;
                }
                break;
            }
            case T_AFR:
            case T_AFRV:
                if (pos < 0.4f) v[P_AV] = d->tipo == T_AFRV ? 0.12f : 0.0f;
                else { v[P_AF] = d->af; v[P_AV] = d->tipo == T_AFRV ? 0.35f : 0.0f; }
                break;
            }
            v[P_AH] += 0.03f * v[P_AV];
            v[P_F0] = f[i].tonica && d->tipo == T_VOGAL ? 1.0f + 0.12f * sinf(PI_F * pos) : 1.0f;
            for (int k = 0; k < P_N; k++) q->p[k][q->n] = v[k];
        }
    }

    if (!quadros_crescer(q, 20)) return 0;
    for (int j = 0; j < 20; j++, q->n++)
        for (int k = 0; k < P_N; k++) q->p[k][q->n] = (k >= P_F1 && k <= P_F3) ? q->p[k][q->n - 1] : silencio[k];

    /* entonação */
    float *f0 = q->p[P_F0];
    int ini = 0;
    for (int i = 0; i <= q->n; i++) {
        int fim_frase = (i == q->n) || (q->p[P_AV][i] == 0 && q->p[P_AF][i] == 0 && q->p[P_AH][i] == 0 &&
                                         i > 0 && q->p[P_AV][i - 1] == 0 && q->p[P_AH][i - 1] == 0 &&
                                         i - ini > 40);
        if (!fim_frase) continue;
        int len = i - ini;
        for (int k = ini; k < i; k++) {
            float prog = len > 1 ? (float)(k - ini) / (float)(len - 1) : 0;
            float queda = prog > 0.85f ? 1.0f - 0.6f * (prog - 0.85f) : 1.0f;
            f0[k] = cfg->tom_hz * f0[k] * (1.08f - 0.18f * prog) * queda;
        }
        ini = i;
    }
    for (int k = ini; k < q->n; k++) if (f0[k] < 20) f0[k] = cfg->tom_hz;

    suavizar(q->p[P_F0], q->n, 6);
    for (int k = P_F1; k <= P_B3; k++) suavizar(q->p[k], q->n, 5);
    suavizar(q->p[P_ZN], q->n, 3);
    suavizar(q->p[P_AV], q->n, 1);
    suavizar(q->p[P_AH], q->n, 1);
    suavizar(q->p[P_AF], q->n, 1);
    suavizar(q->p[P_AB], q->n, 1);
    return 1;
}

typedef struct { float a, b, c, y1, y2; } ress_t;

static void ress_ajustar(ress_t *r, float f, float bw)
{
    const float t = 1.0f / PTBR_VOZ_TAXA;
    r->c = -expf(-2 * PI_F * bw * t);
    r->b = 2 * expf(-PI_F * bw * t) * cosf(2 * PI_F * f * t);
    r->a = 1 - r->b - r->c;
}

static inline float ress(ress_t *r, float x)
{
    float y = r->a * x + r->b * r->y1 + r->c * r->y2;
    r->y2 = r->y1;
    r->y1 = y;
    return y;
}

/* antirressonador */
typedef struct { float a, b, c, x1, x2; } anti_t;

static void anti_ajustar(anti_t *z, float f, float bw)
{
    ress_t r;
    ress_ajustar(&r, f, bw);
    z->a = 1 / r.a;
    z->b = -r.b / r.a;
    z->c = -r.c / r.a;
}

static inline float anti(anti_t *z, float x)
{
    float y = z->a * x + z->b * z->x1 + z->c * z->x2;
    z->x2 = z->x1;
    z->x1 = x;
    return y;
}

static inline float ruido(uint32_t *semente)
{
    uint32_t s = *semente;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    *semente = s;
    return (float)(int32_t)s * (1.0f / 2147483648.0f);
}

/* pulso glotal de Rosenberg */
static inline float rosenberg(float fase)
{
    const float tp = 0.40f, tn = 0.16f;
    if (fase < tp) return 0.5f * (1 - cosf(PI_F * fase / tp));
    if (fase < tp + tn) return cosf(0.5f * PI_F * (fase - tp) / tn);
    return 0;
}

typedef struct {
    float ganho;
    ptbr_voz_saida_t saida;
    void *ctx;
    size_t entregues;
} destino_t;

static float gerar(const quadros_t *q, const ptbr_voz_cfg_t *cfg, destino_t *dst)
{
    ress_t r1 = {0}, r2 = {0}, r3 = {0}, r4 = {0}, r5 = {0}, rnp = {0}, rf = {0};
    anti_t znz = {0};
    ress_ajustar(&r4, 3300, 250);
    ress_ajustar(&r5, 3750, 200);
    ress_ajustar(&rnp, 270, 100);
    float fase = 0, g_ant = 0, dc_x = 0, dc_y = 0, ag_ant = 0, pico = 1e-6f;
    uint32_t semente = 0x1234567u;
    const float realce = cfg->agudos > 0 ? cfg->agudos * 2.0f : 0;
    int16_t bloco[PTBR_VOZ_BLOCO];

    for (int i = 0; i < q->n; i++) {
        float P[P_N];
        for (int k = 0; k < P_N; k++) P[k] = q->p[k][i];
        ress_ajustar(&r1, P[P_F1], P[P_B1]);
        ress_ajustar(&r2, P[P_F2], P[P_B2]);
        ress_ajustar(&r3, P[P_F3], P[P_B3]);
        ress_ajustar(&rf, P[P_FF], P[P_FBW]);
        float zn = P[P_ZN];
        anti_ajustar(&znz, zn > 280 ? zn : 270, 100);
        float av = P[P_AV] * GANHO_VOZ, ah = P[P_AH] * GANHO_ASP;
        float af = P[P_AF] * GANHO_FRIC, ab = P[P_AB] * GANHO_BYP;
        float passo = P[P_F0] / PTBR_VOZ_TAXA;

        for (int k = 0; k < AMOSTRAS_QUADRO; k++) {
            fase += passo;
            if (fase >= 1) fase -= 1;
            float g = rosenberg(fase);
            float glote = g - g_ant;
            g_ant = g;
            float rd = ruido(&semente);

            float x = glote * av + rd * ah;
            x = anti(&znz, ress(&rnp, x));
            x = ress(&r1, ress(&r2, ress(&r3, ress(&r4, ress(&r5, x)))));
            float par = ress(&rf, rd * af) + rd * ab;
            float out = x + par;
            float ag = out + realce * (out - ag_ant);
            ag_ant = out;
            out = ag;
            float o = out - dc_x + 0.995f * dc_y;
            dc_x = out;
            dc_y = o;
            if (fabsf(o) > pico) pico = fabsf(o);
            if (dst) bloco[k] = (int16_t)lrintf(o * dst->ganho);
        }
        if (dst) {
            dst->entregues += AMOSTRAS_QUADRO;
            if (dst->saida(bloco, AMOSTRAS_QUADRO, dst->ctx)) break;
        }
    }
    return pico;
}

static void quadros_liberar(quadros_t *q)
{
    for (int k = 0; k < P_N; k++) SIMPLE_TTS_LIBERAR(q->p[k]);
}

static size_t sintetizar(const quadros_t *q, const ptbr_voz_cfg_t *cfg, ptbr_voz_saida_t saida, void *ctx)
{
    destino_t dst = { 0.85f * 32767.0f / gerar(q, cfg, NULL), saida, ctx, 0 };
    gerar(q, cfg, &dst);
    return dst.entregues;
}

static int montar(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg_in, ptbr_voz_cfg_t *cfg, quadros_t *q)
{
    ptbr_voz_cfg_t padrao = PTBR_VOZ_CFG_PADRAO;
    *cfg = cfg_in ? *cfg_in : padrao;
    if (montar_quadros(f, n, cfg, q) && q->n > 0) return 1;
    quadros_liberar(q);
    return 0;
}

size_t ptbr_voz_sintetizar_blocos(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg_in,
                                  ptbr_voz_saida_t saida, void *ctx)
{
    ptbr_voz_cfg_t cfg;
    quadros_t q = {0};
    if (!saida || !montar(f, n, cfg_in, &cfg, &q)) return 0;
    size_t total = sintetizar(&q, &cfg, saida, ctx);
    quadros_liberar(&q);
    return total;
}

typedef struct { int16_t *pcm; size_t n; } buffer_t;

static int para_buffer(const int16_t *pcm, size_t n, void *ctx)
{
    buffer_t *b = ctx;
    memcpy(b->pcm + b->n, pcm, n * sizeof *pcm);
    b->n += n;
    return 0;
}

int16_t *ptbr_voz_sintetizar(const ptbr_fone_t *f, int n, const ptbr_voz_cfg_t *cfg_in, size_t *n_amostras)
{
    *n_amostras = 0;
    ptbr_voz_cfg_t cfg;
    quadros_t q = {0};
    if (!montar(f, n, cfg_in, &cfg, &q)) return NULL;
    buffer_t b = { SIMPLE_TTS_ALOCAR((size_t)q.n * AMOSTRAS_QUADRO * sizeof(int16_t)), 0 };
    if (b.pcm) *n_amostras = sintetizar(&q, &cfg, para_buffer, &b);
    quadros_liberar(&q);
    return b.pcm;
}

void ptbr_voz_liberar(void *pcm)
{
    SIMPLE_TTS_LIBERAR(pcm);
}

static ptbr_fone_t *fonemas(const char *texto, int *n)
{
    int max = (int)strlen(texto) * 12 + 64;
    ptbr_fone_t *f = SIMPLE_TTS_ALOCAR((size_t)max * sizeof *f);
    *n = f ? ptbr_g2p(texto, f, max) : 0;
    return f;
}

int16_t *ptbr_falar(const char *texto, const ptbr_voz_cfg_t *cfg, size_t *n_amostras)
{
    int n;
    ptbr_fone_t *f = fonemas(texto, &n);
    *n_amostras = 0;
    if (!f) return NULL;
    int16_t *pcm = ptbr_voz_sintetizar(f, n, cfg, n_amostras);
    SIMPLE_TTS_LIBERAR(f);
    return pcm;
}

size_t ptbr_falar_blocos(const char *texto, const ptbr_voz_cfg_t *cfg, ptbr_voz_saida_t saida, void *ctx)
{
    int n;
    ptbr_fone_t *f = fonemas(texto, &n);
    if (!f) return 0;
    size_t total = ptbr_voz_sintetizar_blocos(f, n, cfg, saida, ctx);
    SIMPLE_TTS_LIBERAR(f);
    return total;
}
