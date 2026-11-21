#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L   /* popen/pclose */
#endif
#include "plataforma.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>

void plataforma_iniciar(void)
{
    SetConsoleOutputCP(CP_UTF8);
}

static char *para_utf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = malloc((size_t)n);
    if (s) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

char **plataforma_args_utf8(int argc, char **argv)
{
    int n;
    wchar_t **wv = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!wv || n != argc) return argv;
    char **v = calloc((size_t)n + 1, sizeof *v);
    if (!v) return argv;
    for (int i = 0; i < n; i++) v[i] = para_utf8(wv[i]);
    LocalFree(wv);
    return v;
}

int plataforma_ler_linha(char *buf, size_t tam)
{
    wchar_t w[1024];
    DWORD lidos = 0;
    if (!ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), w, 1023, &lidos, NULL)) {
        if (!fgets(buf, (int)tam, stdin)) return -1;
    } else {
        if (lidos == 0) return -1;
        w[lidos] = 0;
        WideCharToMultiByte(CP_UTF8, 0, w, -1, buf, (int)tam, NULL, NULL);
    }
    buf[strcspn(buf, "\r\n")] = 0;
    return buf[0] != 0;
}

int plataforma_tocar(const int16_t *pcm, size_t n, int taxa_hz)
{
    WAVEFORMATEX fmt = {0};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 1;
    fmt.nSamplesPerSec = (DWORD)taxa_hz;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 2;
    fmt.nAvgBytesPerSec = (DWORD)taxa_hz * 2;

    HANDLE fim = CreateEvent(NULL, FALSE, FALSE, NULL);
    HWAVEOUT dev;
    if (waveOutOpen(&dev, WAVE_MAPPER, &fmt, (DWORD_PTR)fim, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(fim);
        return 0;
    }
    WAVEHDR h = {0};
    h.lpData = (LPSTR)pcm;
    h.dwBufferLength = (DWORD)(n * 2);
    waveOutPrepareHeader(dev, &h, sizeof h);
    waveOutWrite(dev, &h, sizeof h);
    while (!(h.dwFlags & WHDR_DONE)) WaitForSingleObject(fim, 200);
    waveOutUnprepareHeader(dev, &h, sizeof h);
    waveOutClose(dev);
    CloseHandle(fim);
    return 1;
}

double plataforma_ms(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER t;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}

#else
#include <time.h>

void plataforma_iniciar(void) {}

char **plataforma_args_utf8(int argc, char **argv)
{
    (void)argc;
    return argv;
}

int plataforma_ler_linha(char *buf, size_t tam)
{
    if (!fgets(buf, (int)tam, stdin)) return -1;
    buf[strcspn(buf, "\r\n")] = 0;
    return buf[0] != 0;
}

int plataforma_tocar(const int16_t *pcm, size_t n, int taxa_hz)
{
#ifdef __linux__
    char cmd[96];
    snprintf(cmd, sizeof cmd, "aplay -q -t raw -f S16_LE -c 1 -r %d 2>/dev/null", taxa_hz);
    FILE *p = popen(cmd, "w");
    if (!p) return 0;
    fwrite(pcm, sizeof *pcm, n, p);
    return pclose(p) == 0;
#else
    (void)pcm; (void)n; (void)taxa_hz;
    return 0;
#endif
}

double plataforma_ms(void)
{
    return (double)clock() * 1000.0 / CLOCKS_PER_SEC;
}
#endif
