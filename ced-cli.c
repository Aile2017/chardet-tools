/*
 * ced-cli: charset detector using ced.dll (Google Compact Encoding Detection)
 *
 * Loads ced.dll at runtime (same directory as this exe).
 * Usage: ced-cli [file...]
 *   With no file arguments, reads from stdin.
 *   With multiple files, prints "filename: CHARSET" per line.
 *
 * ced_detect_encoding() takes the entire input at once, so we read the
 * whole file into memory before calling it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include <windows.h>

#define DLL_NAME "ced.dll"
#define INITIAL_CAP (64 * 1024)

typedef const char* (__cdecl *FnCedDetect)(const char*, int, int*);

static FnCedDetect ced_detect;

static HMODULE load_dll(void)
{
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char* slash = strrchr(path, '\\');
    if (slash) strcpy(slash + 1, DLL_NAME);
    else       strcpy(path, DLL_NAME);

    HMODULE h = LoadLibraryA(path);
    if (!h) {
        fprintf(stderr, "Error: cannot load %s\n", DLL_NAME);
        return NULL;
    }

    ced_detect = (FnCedDetect)GetProcAddress(h, "ced_detect_encoding");
    if (!ced_detect) {
        fprintf(stderr, "Error: missing ced_detect_encoding in %s\n", DLL_NAME);
        FreeLibrary(h);
        return NULL;
    }
    return h;
}

/* Read entire file into a malloc'd buffer. Returns NULL on error. */
static char* read_all(FILE* fp, size_t* out_len)
{
    size_t cap = INITIAL_CAP;
    size_t len = 0;
    char*  buf = (char*)malloc(cap);
    if (!buf) return NULL;

    size_t n;
    while ((n = fread(buf + len, 1, cap - len, fp)) > 0) {
        len += n;
        if (len == cap) {
            cap *= 2;
            char* tmp = (char*)realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
    }
    *out_len = len;
    return buf;
}

static void detect(FILE* fp, const char* label)
{
    size_t len = 0;
    char*  buf = read_all(fp, &len);
    const char* enc = "unknown";

    if (buf && len > 0) {
        int reliable = 0;
        const char* result = ced_detect(buf, (int)len, &reliable);
        if (result && *result) enc = result;
    }

    if (label)
        printf("%s: %s\n", label, enc);
    else
        printf("%s\n", enc);

    free(buf);
}

int main(int argc, char** argv)
{
    HMODULE h = load_dll();
    if (!h) return 2;

    int err = 0;
    if (argc < 2) {
        _setmode(_fileno(stdin), _O_BINARY);
        detect(stdin, NULL);
    } else {
        for (int i = 1; i < argc; i++) {
            FILE* fp = fopen(argv[i], "rb");
            if (!fp) { perror(argv[i]); err = 1; continue; }
            detect(fp, argc > 2 ? argv[i] : NULL);
            fclose(fp);
        }
    }

    FreeLibrary(h);
    return err;
}
