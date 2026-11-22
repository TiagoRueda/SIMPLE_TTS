/* texto -> fonemas */
#include "ptbr_g2p.h"

#include <stdio.h>
#include <string.h>

#define PAL_MAX 40

typedef uint16_t letra_t;

static letra_t minuscula(uint32_t c)
{
    if (c >= 'A' && c <= 'Z') return (letra_t)(c + 32);
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return (letra_t)(c + 32);
    return (letra_t)c;
}

/* letra sem acento */
static char base(letra_t c)
{
    switch (c) {
    case 0xE0: case 0xE1: case 0xE2: case 0xE3: return 'a';
    case 0xE9: case 0xEA: return 'e';
    case 0xED: return 'i';
    case 0xF3: case 0xF4: case 0xF5: return 'o';
    case 0xFA: case 0xFC: return 'u';
    case 0xE7: return 'c';
    case 'y': return 'i';
    default: return c < 128 ? (char)c : 0;
    }
}

static int eh_letra(letra_t c) { return (c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7); }

static int vogal(letra_t c)
{
    char b = base(c);
    return c != 0xE7 && (b == 'a' || b == 'e' || b == 'i' || b == 'o' || b == 'u');
}

static int acento_tonico(letra_t c)
{
    return c == 0xE1 || c == 0xE9 || c == 0xED || c == 0xF3 || c == 0xFA ||
           c == 0xE2 || c == 0xEA || c == 0xF4;
}

static int til(letra_t c) { return c == 0xE3 || c == 0xF5; }

static int frontal(letra_t c) { char b = base(c); return c != 0xE7 && (b == 'e' || b == 'i'); }

static int em(letra_t c, const char *lista) { return c < 128 && c && strchr(lista, (char)c) != NULL; }

static size_t para_utf8(const letra_t *w, int n, char *out, size_t tam)
{
    size_t k = 0;
    for (int i = 0; i < n && k + 3 < tam; i++) {
        if (w[i] < 0x80) out[k++] = (char)w[i];
        else { out[k++] = (char)(0xC0 | (w[i] >> 6)); out[k++] = (char)(0x80 | (w[i] & 0x3F)); }
    }
    out[k] = 0;
    return k;
}

typedef struct {
    ptbr_fone_t *out;
    int n, max;
} saida_t;

static void por(saida_t *s, const char *f, int tonica)
{
    if (s->n >= s->max) return;
    ptbr_fone_t *p = &s->out[s->n++];
    memset(p, 0, sizeof *p);
    size_t k = strlen(f);
    if (k > PTBR_FONE_MAX - 1) k = PTBR_FONE_MAX - 1;
    memcpy(p->fone, f, k);
    p->tonica = (uint8_t)tonica;
}

/* palavras átonas */
static const char *const ATONAS[] = {
    "a", "o", "as", "os", "e", "de", "do", "da", "dos", "das", "que", "se", "me", "te", "lhe",
    "lhes", "em", "no", "na", "nos", "nas", "por", "com", "ao", "aos", "à", "às", "nem", "num",
    "numa", "pelo", "pela", "pelos", "pelas", NULL,
};

/* exceções (' = tônica) */
static const struct { const char *palavra, *fones; } EXCECOES[] = {
    { "cinquenta", "s i~ k w 'e~ t a" },
    { "sete", "s 'E tS i" },
    { "dezessete", "d e z e s 'E tS i" },
    { "nove", "n 'O v i" },
    { "dezenove", "d e z e n 'O v i" },
    { "sirene", "s i r 'E n i" },
    { "sirenes", "s i r 'E n i s" },
    { "porta", "p 'O r t a" },
    { "portas", "p 'O r t a s" },
    { "teste", "t 'E s tS i" },
    { "testes", "t 'E s tS i s" },
    { "próximo", "p r 'O s i m u" },
    { "próxima", "p r 'O s i m a" },
    { "máximo", "m 'a s i m u" },
    { "máxima", "m 'a s i m a" },
    { "auxílio", "a w s 'i l i u" },
    { "táxi", "t 'a k s i" },
    { "tóxico", "t 'O k s i k u" },
    { "tóxicos", "t 'O k s i k u s" },
    { "fixo", "f 'i k s u" },
    { "anexo", "a n 'E k s u" },
    { "conexão", "k o n e k s 'a~ w~" },
    { "oxigênio", "o k s i Z 'e n i u" },
    { "fumaça", "f u m 'a s a" },
    { "muito", "m 'u~ j~ t u" },
    { "muita", "m 'u~ j~ t a" },
    { "muitos", "m 'u~ j~ t u s" },
    { "muitas", "m 'u~ j~ t a s" },
    { "linguiça", "l i~ g w 'i s a" },
    { "tranquilo", "t r a~ k w 'i l u" },
    { NULL, NULL },
};

static int na_lista(const char *const *lista, const char *p)
{
    for (int i = 0; lista[i]; i++)
        if (strcmp(lista[i], p) == 0) return 1;
    return 0;
}

/* "s 'e" -> fonemas (' = tônica) */
static void escrever_fones(saida_t *s, const char *f)
{
    while (*f) {
        while (*f == ' ') f++;
        int t = (*f == '\'');
        if (t) f++;
        char tmp[PTBR_FONE_MAX] = {0};
        int k = 0;
        while (*f && *f != ' ' && k < PTBR_FONE_MAX - 1) tmp[k++] = *f++;
        if (k) por(s, tmp, t);
    }
}

static int excecao(saida_t *s, const char *p)
{
    for (int i = 0; EXCECOES[i].palavra; i++) {
        if (strcmp(EXCECOES[i].palavra, p) != 0) continue;
        escrever_fones(s, EXCECOES[i].fones);
        return 1;
    }
    return 0;
}

/* ---------- siglas ---------- */

/* nome de cada letra, de a a z */
static const char *const LETRAS[26] = {
    "'a", "b 'e", "s 'e", "d 'e", "'E", "'E f i", "Z 'e", "a g 'a", "'i", "Z 'O t a",
    "k 'a", "'E l i", "'e~ m i", "'e~ n i", "'O", "p 'e", "k 'e", "'E R i", "'E s i", "t 'e",
    "'u", "v 'e", "d 'a b l i u", "S 'i s", "'i p s i l o~", "z 'e",
};

/* Sigla em maiúsculas que não dá para ler como palavra: sem vogal (RGB, GPS, TV), com
   consoante final que o português não tem (USP) ou com encontro impossível (IBGE).
   As que se leem como palavra (ONU, NASA) seguem as regras normais. */
static int soletrar(const letra_t *w, int n)
{
    int tem_vogal = 0;
    for (int i = 0; i < n; i++) tem_vogal |= vogal(w[i]);
    if (!tem_vogal) return 1;
    if (!vogal(w[n - 1]) && !em(w[n - 1], "slrmnzx")) return 1;
    for (int i = 0; i + 1 < n; i++) {
        if (vogal(w[i]) || vogal(w[i + 1])) continue;
        int grupo = em(w[i], "bcdfgptv") && em(w[i + 1], "rl");     /* pr, bl, tr... */
        int coda = em(w[i], "slrmnx");                                /* ps, rt, nd... */
        if (!grupo && !coda) return 1;
    }
    return 0;
}

static void letra_a_letra(saida_t *s, const letra_t *w, int n)
{
    for (int i = 0; i < n; i++) {
        if (w[i] < 'a' || w[i] > 'z') continue;
        int inicio = s->n;
        escrever_fones(s, LETRAS[w[i] - 'a']);
        if (s->n > inicio) s->out[s->n - 1].fim_palavra = 1;
    }
}

/* radicais em que x = ks */
static int x_ks(const char *palavra)
{
    static const char *const RADICAIS[] = {
        "fix", "flex", "nex", "tox", "tóx", "oxi", "sex", "box", "táx", "taxi", "plex", "luxem",
        "axil", "maxil", "fluxo", "paradox", "ortodox", "léxi", "lexi", "doxo", NULL,
    };
    for (int i = 0; RADICAIS[i]; i++)
        if (strstr(palavra, RADICAIS[i])) return 1;
    return 0;
}

enum { NADA, NUCLEO, SEMIVOGAL, MUDA };

static void palavra(saida_t *s, const letra_t *w, int n)
{
    char u8[PAL_MAX * 2 + 1];
    para_utf8(w, n, u8, sizeof u8);
    int inicio = s->n;

    if (!excecao(s, u8)) {
        uint8_t papel[PAL_MAX] = {0};
        int nucleos[PAL_MAX], nn = 0;

        /* núcleos e semivogais */
        for (int i = 0; i < n; i++) {
            if (!vogal(w[i])) continue;
            char b = base(w[i]);
            letra_t ant = i > 0 ? w[i - 1] : 0;

            if (b == 'u' && (ant == 'q' || ant == 'g') && i + 1 < n && vogal(w[i + 1])) {
                papel[i] = (w[i] != 0xFC && frontal(w[i + 1])) ? MUDA : SEMIVOGAL;
                continue;
            }
            if (i > 0 && papel[i - 1] == NUCLEO) {
                if (til(ant) && (b == 'o' || b == 'e')) { papel[i] = SEMIVOGAL; continue; }
                if ((b == 'i' || b == 'u') && !acento_tonico(w[i]) && base(ant) != b) {
                    letra_t p1 = i + 1 < n ? w[i + 1] : 0, p2 = i + 2 < n ? w[i + 2] : 0;
                    int hiato = (p1 == 'n' && p2 == 'h') ||
                                (em(p1, "mnrlz") && (i + 2 >= n || !vogal(p2)));
                    if (!hiato) { papel[i] = SEMIVOGAL; continue; }
                }
            }
            papel[i] = NUCLEO;
            nucleos[nn++] = i;
        }

        /* sílaba tônica */
        int ton = -1;
        if (!na_lista(ATONAS, u8) && nn > 0) {
            for (int k = 0; k < nn && ton < 0; k++) if (acento_tonico(w[nucleos[k]])) ton = nucleos[k];
            for (int k = 0; k < nn && ton < 0; k++) if (til(w[nucleos[k]])) ton = nucleos[k];
            if (ton < 0) {
                letra_t u = w[n - 1], p = n > 1 ? w[n - 2] : 0, pp = n > 2 ? w[n - 3] : 0;
                int paroxitona = em(u, "aeo") ||
                                 (u == 's' && em(p, "aeo")) ||
                                 (u == 'm' && em(p, "ae")) ||
                                 (u == 's' && p == 'n' && pp == 'e');
                ton = (paroxitona && nn >= 2) ? nucleos[nn - 2] : nucleos[nn - 1];
            }
        }

        /* letras -> fonemas */
        uint8_t usada[PAL_MAX] = {0};
        int nasal_ant = 0;
        for (int i = 0; i < n; i++) {
            if (usada[i]) continue;
            letra_t c = w[i];
            char b = base(c);
            letra_t ant = i > 0 ? w[i - 1] : 0;
            letra_t p1 = i + 1 < n ? w[i + 1] : 0, p2 = i + 2 < n ? w[i + 2] : 0;

            if (vogal(c)) {
                if (papel[i] == MUDA) continue;
                if (papel[i] == SEMIVOGAL) {
                    int nas = nasal_ant;
                    if (b == 'u' && ant && base(ant) == 'o' && !nas) continue;
                    if (ant == 'q' || ant == 'g') nas = 0;
                    por(s, (b == 'i' || b == 'e') ? (nas ? "j~" : "j") : (nas ? "w~" : "w"), 0);
                    continue;
                }
                int t = (i == ton);
                int nasal = til(c);
                int final_nasal = 0;
                if ((p1 == 'm' || p1 == 'n') && (i + 2 >= n || (!vogal(p2) && p2 != 'h'))) {
                    nasal = 1;
                    usada[i + 1] = 1;
                    final_nasal = (i + 2 >= n) || (p2 == 's' && i + 3 >= n);
                } else if ((t || b == 'i' || b == 'u') &&
                           ((p1 == 'n' && p2 == 'h') || ((p1 == 'm' || p1 == 'n') && vogal(p2)))) {
                    nasal = 1;
                }
                int l_final = (p1 == 'l' && i + 2 >= n);
                int final_atona = !t && !nasal && (i == n - 1 || (i == n - 2 && w[n - 1] == 's'));
                char v[PTBR_FONE_MAX] = {0};
                switch (b) {
                case 'e':
                    v[0] = ((c == 0xE9 || (c == 'e' && t && l_final)) && !nasal) ? 'E' : (final_atona ? 'i' : 'e');
                    break;
                case 'o':
                    v[0] = ((c == 0xF3 || (c == 'o' && t && l_final)) && !nasal) ? 'O' : (final_atona ? 'u' : 'o');
                    break;
                default:
                    v[0] = b;
                    break;
                }
                if (nasal) v[1] = '~';
                por(s, v, t);
                if (final_nasal && b == 'a' && p1 == 'm') por(s, "w~", 0);
                else if (final_nasal && b == 'e') por(s, "j~", 0);
                nasal_ant = nasal;
                continue;
            }

            nasal_ant = 0;
            switch (b) {
            case 'b': case 'd': case 'f': case 'k': case 'p': case 't': case 'v': {
                char f[2] = { b, 0 };
                por(s, f, 0);
                break;
            }
            case 'c':
                if (c == 0xE7) por(s, "s", 0);
                else if (p1 == 'h') { por(s, "S", 0); usada[i + 1] = 1; }
                else por(s, frontal(p1) ? "s" : "k", 0);
                break;
            case 'g': por(s, frontal(p1) ? "Z" : "g", 0); break;
            case 'q': por(s, "k", 0); break;
            case 'j': por(s, "Z", 0); break;
            case 'l':
                if (p1 == 'h') { por(s, "L", 0); usada[i + 1] = 1; }
                else por(s, (i == n - 1 || !vogal(p1)) ? "w" : "l", 0);
                break;
            case 'm': por(s, "m", 0); break;
            case 'n':
                if (p1 == 'h') { por(s, "J", 0); usada[i + 1] = 1; }
                else por(s, "n", 0);
                break;
            case 'r':
                if (p1 == 'r') { por(s, "R", 0); usada[i + 1] = 1; }
                else por(s, (i == 0 || em(ant, "nls")) ? "R" : "r", 0);
                break;
            case 's':
                if (p1 == 's' || p1 == 0xE7) { por(s, "s", 0); usada[i + 1] = 1; }
                else if (p1 == 'c' && frontal(p2)) { por(s, "s", 0); usada[i + 1] = 1; }
                else if (i > 0 && vogal(ant) && vogal(p1)) por(s, "z", 0);
                else por(s, (p1 && !vogal(p1) && em(p1, "bdgvzjmnlr")) ? "z" : "s", 0);
                break;
            case 'x':
                if (i == 0 || ant == 'n') por(s, "S", 0);
                else if (p1 == 'c' && frontal(p2)) { por(s, "s", 0); usada[i + 1] = 1; }
                else if (i == 1 && base(ant) == 'e') por(s, vogal(p1) ? "z" : "s", 0);
                else if ((vogal(ant) && vogal(p1) && x_ks(u8)) || i == n - 1) { por(s, "k", 0); por(s, "s", 0); }
                else por(s, "S", 0);
                break;
            case 'z': por(s, i == n - 1 ? "s" : "z", 0); break;
            case 'w': por(s, "w", 0); break;
            default: break;
            }
        }
    }

    /* t/d antes de i -> tS/dZ */
    for (int k = inicio; k + 1 < s->n; k++) {
        const char *prox = s->out[k + 1].fone;
        int antes_i = !strcmp(prox, "i") || !strcmp(prox, "i~");
        int antes_cons = !strchr("aeiouEOjwrlRL", prox[0]);
        if (!antes_i && !antes_cons) continue;
        if (strcmp(s->out[k].fone, "t") == 0) strcpy(s->out[k].fone, "tS");
        else if (strcmp(s->out[k].fone, "d") == 0) strcpy(s->out[k].fone, "dZ");
    }
    if (s->n > inicio) s->out[s->n - 1].fim_palavra = 1;
}

static const char *const UNIDADES[] = {
    "zero", "um", "dois", "três", "quatro", "cinco", "seis", "sete", "oito", "nove", "dez",
    "onze", "doze", "treze", "catorze", "quinze", "dezesseis", "dezessete", "dezoito", "dezenove",
};
static const char *const DEZENAS[] = {
    "", "", "vinte", "trinta", "quarenta", "cinquenta", "sessenta", "setenta", "oitenta", "noventa",
};
static const char *const CENTENAS[] = {
    "", "cento", "duzentos", "trezentos", "quatrocentos", "quinhentos", "seiscentos",
    "setecentos", "oitocentos", "novecentos",
};

static void juntar(char *buf, size_t tam, const char *t)
{
    size_t k = strlen(buf);
    if (k + 1 < tam) snprintf(buf + k, tam - k, "%s", t);
}

static void ate_999(unsigned v, char *buf, size_t tam)
{
    if (v == 100) { juntar(buf, tam, "cem"); return; }
    unsigned c = v / 100, r = v % 100;
    if (c) juntar(buf, tam, CENTENAS[c]);
    if (c && r) juntar(buf, tam, " e ");
    if (r && r < 20) juntar(buf, tam, UNIDADES[r]);
    else if (r) {
        juntar(buf, tam, DEZENAS[r / 10]);
        if (r % 10) { juntar(buf, tam, " e "); juntar(buf, tam, UNIDADES[r % 10]); }
    }
}

void ptbr_numero_extenso(unsigned long v, char *buf, size_t tam)
{
    buf[0] = 0;
    if (v > 999999999UL) v = 999999999UL;
    if (v == 0) { juntar(buf, tam, "zero"); return; }
    unsigned grupos[3] = { (unsigned)(v / 1000000), (unsigned)(v / 1000 % 1000), (unsigned)(v % 1000) };
    int ultimo = 2;
    while (!grupos[ultimo]) ultimo--;
    int escreveu = 0;
    for (int g = 0; g < 3; g++) {
        unsigned x = grupos[g];
        if (!x) continue;
        if (escreveu) juntar(buf, tam, (g == ultimo && (x < 100 || x % 100 == 0)) ? " e " : " ");
        if (g == 1 && x == 1) juntar(buf, tam, "mil");
        else {
            ate_999(x, buf, tam);
            if (g == 0) juntar(buf, tam, x == 1 ? " milhão" : " milhões");
            if (g == 1) juntar(buf, tam, " mil");
        }
        escreveu = 1;
    }
}

static uint32_t ler_utf8(const unsigned char **p)
{
    uint32_t c = *(*p)++;
    if (c < 0x80) return c;
    int k = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    c &= 0x3Fu >> k;
    while (k-- > 0 && (**p & 0xC0) == 0x80) c = (c << 6) | (*(*p)++ & 0x3F);
    return c;
}

static void pausa(saida_t *s, int longa)
{
    if (s->n == 0) return;
    const char *f = longa ? "__" : "_";
    ptbr_fone_t *u = &s->out[s->n - 1];
    if (u->fone[0] == '_') {
        if (longa) strcpy(u->fone, "__");
        return;
    }
    por(s, f, 0);
}

/* Sigla (2 a 6 letras, todas maiúsculas sem acento) que não se lê: letra por letra. */
static void fechar_palavra(saida_t *s, const letra_t *w, int n, int maiusculas)
{
    if (n >= 2 && n <= 6 && maiusculas == n && soletrar(w, n)) letra_a_letra(s, w, n);
    else palavra(s, w, n);
}

static void processar(saida_t *s, const char *texto)
{
    const unsigned char *p = (const unsigned char *)texto;
    letra_t w[PAL_MAX];
    int n = 0, maiusculas = 0;
    while (*p) {
        const unsigned char *antes = p;
        uint32_t c = ler_utf8(&p);
        letra_t l = minuscula(c);
        if (eh_letra(l)) {
            if (n < PAL_MAX) w[n++] = l;
            maiusculas += (c >= 'A' && c <= 'Z');
            continue;
        }
        if (n) { fechar_palavra(s, w, n, maiusculas); n = 0; maiusculas = 0; }
        if (c >= '0' && c <= '9') {
            unsigned long v = 0;
            p = antes;
#define DIG(x) ((x) >= '0' && (x) <= '9')
            while (DIG(*p) || (*p == '.' && DIG(p[1]) && DIG(p[2]) && DIG(p[3]) && !DIG(p[4]))) {
                if (*p != '.') v = v * 10 + (unsigned long)(*p - '0');
                p++;
            }
            char ext[160];
            ptbr_numero_extenso(v, ext, sizeof ext);
            processar(s, ext);
        } else if (c == '.' || c == '!' || c == '?' || c == '\n') {
            pausa(s, 1);
        } else if (c == ',' || c == ';' || c == ':' || c == '(' || c == ')') {
            pausa(s, 0);
        }
    }
    if (n) fechar_palavra(s, w, n, maiusculas);
}

int ptbr_g2p(const char *texto, ptbr_fone_t *out, int max)
{
    saida_t s = { out, 0, max };
    if (!texto || max <= 0) return 0;
    processar(&s, texto);
    return s.n;
}

static const struct { const char *sampa, *ipa; } IPA[] = {
    { "E", "ɛ" }, { "O", "ɔ" }, { "a~", "ã" }, { "e~", "ẽ" }, { "i~", "ĩ" }, { "o~", "õ" },
    { "u~", "ũ" }, { "j~", "j̃" }, { "w~", "w̃" }, { "tS", "tʃ" }, { "dZ", "dʒ" }, { "S", "ʃ" },
    { "Z", "ʒ" }, { "J", "ɲ" }, { "L", "ʎ" }, { "r", "ɾ" }, { "R", "x" }, { NULL, NULL },
};

void ptbr_g2p_formatar(const ptbr_fone_t *f, int n, int ipa, char *buf, size_t tam)
{
    buf[0] = 0;
    for (int i = 0; i < n; i++) {
        if (f[i].fone[0] == '_') { juntar(buf, tam, f[i].fone[1] ? " ‖ " : " | "); continue; }
        const char *sim = f[i].fone;
        if (ipa)
            for (int k = 0; IPA[k].sampa; k++)
                if (strcmp(IPA[k].sampa, sim) == 0) { sim = IPA[k].ipa; break; }
        if (f[i].tonica) juntar(buf, tam, ipa ? "ˈ" : "'");
        juntar(buf, tam, sim);
        if (!ipa) juntar(buf, tam, " ");
        if (f[i].fim_palavra) juntar(buf, tam, " ");
    }
}
