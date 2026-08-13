/*
 * uchardet-cli: charset detector using uchardet.dll
 *
 * Loads uchardet.dll at runtime (same directory as this exe).
 * Usage: uchardet-cli [file...]
 *   With no file arguments, reads from stdin.
 *   With multiple files, prints "filename: CHARSET" per line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include <windows.h>

#define BUFFER_SIZE 65536
#define DLL_NAME    "uchardet.dll"

typedef struct uchardet* uchardet_t;
typedef uchardet_t  (__cdecl *FnNew)    (void);
typedef void        (__cdecl *FnDelete) (uchardet_t);
typedef int         (__cdecl *FnHandle) (uchardet_t, const char*, size_t);
typedef void        (__cdecl *FnEnd)    (uchardet_t);
typedef void        (__cdecl *FnReset)  (uchardet_t);
typedef const char* (__cdecl *FnGetEnc) (uchardet_t, size_t);

static FnNew    ud_new;
static FnDelete ud_delete;
static FnHandle ud_handle;
static FnEnd    ud_end;
static FnReset  ud_reset;
static FnGetEnc ud_getenc;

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

    ud_new    = (FnNew)   GetProcAddress(h, "uchardet_new");
    ud_delete = (FnDelete)GetProcAddress(h, "uchardet_delete");
    ud_handle = (FnHandle)GetProcAddress(h, "uchardet_handle_data");
    ud_end    = (FnEnd)   GetProcAddress(h, "uchardet_data_end");
    ud_reset  = (FnReset) GetProcAddress(h, "uchardet_reset");
    ud_getenc = (FnGetEnc)GetProcAddress(h, "uchardet_get_encoding");

    if (!ud_new || !ud_delete || !ud_handle || !ud_end || !ud_reset || !ud_getenc) {
        fprintf(stderr, "Error: missing exports in %s\n", DLL_NAME);
        FreeLibrary(h);
        return NULL;
    }
    return h;
}

static void detect(uchardet_t ud, FILE* fp, const char* label)
{
    static char buf[BUFFER_SIZE];
    size_t len;
    ud_reset(ud);
    while ((len = fread(buf, 1, BUFFER_SIZE, fp)) > 0)
        ud_handle(ud, buf, len);
    ud_end(ud);

    const char* enc = ud_getenc(ud, 0);
    if (label)
        printf("%s: %s\n", label, (enc && *enc) ? enc : "unknown");
    else
        printf("%s\n", (enc && *enc) ? enc : "unknown");
}

int main(int argc, char** argv)
{
    HMODULE h = load_dll();
    if (!h) return 2;

    uchardet_t ud = ud_new();
    if (!ud) { fprintf(stderr, "Error: uchardet_new() failed\n"); FreeLibrary(h); return 2; }

    int err = 0;
    if (argc < 2) {
        _setmode(_fileno(stdin), _O_BINARY);
        detect(ud, stdin, NULL);
    } else {
        for (int i = 1; i < argc; i++) {
            FILE* fp = fopen(argv[i], "rb");
            if (!fp) { perror(argv[i]); err = 1; continue; }
            detect(ud, fp, argc > 2 ? argv[i] : NULL);
            fclose(fp);
        }
    }

    ud_delete(ud);
    FreeLibrary(h);
    return err;
}
