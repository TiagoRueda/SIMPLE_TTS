/* compara o ptbr_g2p com um dicionário (palavra<TAB>fonemas) lido da entrada padrão */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ptbr_g2p.h"

#define MAXF 64

typedef struct { char s[MAXF][4]; int n; } seq_t;

static const char *normalizar(const char *x)
{
    if (!strcmp(x, "X")) return "r";
    return x;
}

static int consoante(const char *x)
{
    return !strchr("aeiouEOjw", x[0]);
}

/* diferenças de sotaque do dicionário que não contam como erro */
static void seq_dic(const char *palavra, char *fones, seq_t *q, int convencoes)
{
    seq_t t = {0};
    for (char *x = strtok(fones, " \t\r\n"); x && t.n < MAXF; x = strtok(NULL, " \t\r\n"))
        snprintf(t.s[t.n++], 4, "%s", normalizar(x));
    q->n = 0;
    for (int i = 0; i < t.n; i++) {
        if (convencoes) {
            if (!strcmp(t.s[i], "R") && i > 0 && i + 1 < t.n && consoante(t.s[i + 1]) && !consoante(t.s[i - 1])) {
                strcpy(q->s[q->n++], "r");
                continue;
            }
            if (!strcmp(t.s[i], "w") && i > 0 && !strcmp(t.s[i - 1], "o") && strstr(palavra, "ou")) continue;
        }
        strcpy(q->s[q->n++], t.s[i]);
    }
}

static void seq_nosso(const char *palavra, seq_t *q)
{
    ptbr_fone_t f[MAXF];
    int n = ptbr_g2p(palavra, f, MAXF);
    q->n = 0;
    for (int i = 0; i < n && q->n < MAXF; i++)
        if (f[i].fone[0] != '_') memcpy(q->s[q->n++], f[i].fone, 4);
}

typedef struct { char de[4], para[4]; int n; char ex[3][40]; } troca_t;
static troca_t trocas[2048];
static int n_trocas;

static void contar(const char *de, const char *para, const char *palavra)
{
    for (int i = 0; i < n_trocas; i++) {
        if (strcmp(trocas[i].de, de) || strcmp(trocas[i].para, para)) continue;
        if (trocas[i].n < 3) snprintf(trocas[i].ex[trocas[i].n], 40, "%s", palavra);
        trocas[i].n++;
        return;
    }
    if (n_trocas >= 2048) return;
    troca_t *t = &trocas[n_trocas++];
    snprintf(t->de, 4, "%s", de);
    snprintf(t->para, 4, "%s", para);
    snprintf(t->ex[0], 40, "%s", palavra);
    t->n = 1;
}

static int comparar(const seq_t *a, const seq_t *b, const char *palavra)
{
    static int d[MAXF + 1][MAXF + 1];
    for (int i = 0; i <= a->n; i++) d[i][0] = i;
    for (int j = 0; j <= b->n; j++) d[0][j] = j;
    for (int i = 1; i <= a->n; i++)
        for (int j = 1; j <= b->n; j++) {
            int c = d[i - 1][j - 1] + (strcmp(a->s[i - 1], b->s[j - 1]) != 0);
            if (d[i - 1][j] + 1 < c) c = d[i - 1][j] + 1;
            if (d[i][j - 1] + 1 < c) c = d[i][j - 1] + 1;
            d[i][j] = c;
        }
    int i = a->n, j = b->n;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + (strcmp(a->s[i - 1], b->s[j - 1]) != 0)) {
            if (strcmp(a->s[i - 1], b->s[j - 1])) contar(a->s[i - 1], b->s[j - 1], palavra);
            i--; j--;
        } else if (i > 0 && d[i][j] == d[i - 1][j] + 1) {
            contar(a->s[i - 1], "-", palavra);
            i--;
        } else {
            contar("-", b->s[j - 1], palavra);
            j--;
        }
    }
    return d[a->n][b->n];
}

static int por_n(const void *x, const void *y) { return ((const troca_t *)y)->n - ((const troca_t *)x)->n; }

static void imprimir(const seq_t *q)
{
    for (int i = 0; i < q->n; i++) printf("%s%s", i ? " " : "", q->s[i]);
}

int main(int argc, char **argv)
{
    int mostrar = argc > 1 ? atoi(argv[1]) : 25;
    int convencoes = !(argc > 2 && !strcmp(argv[2], "--estrito"));
    char linha[512];
    long palavras = 0, certas = 0, fones = 0, erros = 0, mostrados = 0;
    while (fgets(linha, sizeof linha, stdin)) {
        char *tab = strchr(linha, '\t');
        if (!tab) continue;
        *tab = 0;
        if (!linha[0] || strchr(linha, '-')) continue;
        seq_t dic, nosso;
        seq_dic(linha, tab + 1, &dic, convencoes);
        if (!dic.n) continue;
        seq_nosso(linha, &nosso);
        int e = comparar(&nosso, &dic, linha);
        palavras++;
        fones += dic.n;
        erros += e;
        if (!e) certas++;
        else if (mostrados < mostrar && palavras % 97 == 0) {
            printf("  %-18s nosso: ", linha); imprimir(&nosso);
            printf("   dic: "); imprimir(&dic); printf("\n");
            mostrados++;
        }
    }
    printf("\npalavras: %ld | iguais ao dicionário: %ld (%.1f%%) | erro por fonema: %.2f%%\n",
           palavras, certas, 100.0 * certas / (palavras ? palavras : 1), 100.0 * erros / (fones ? fones : 1));
    qsort(trocas, (size_t)n_trocas, sizeof trocas[0], por_n);
    printf("\ntrocas mais comuns (nosso -> dicionário):\n");
    for (int i = 0; i < n_trocas && i < 25; i++)
        printf("  %-3s -> %-3s %6d   ex.: %s, %s, %s\n", trocas[i].de, trocas[i].para, trocas[i].n,
               trocas[i].ex[0], trocas[i].ex[1], trocas[i].ex[2]);
    return 0;
}
