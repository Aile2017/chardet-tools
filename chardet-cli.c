/*
 * chardet-cli: charset detector using chardet.dll
 *
 * Loads chardet.dll at runtime (same directory as this exe).
 * Usage: chardet-cli [file...]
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
#define DLL_NAME    "chardet.dll"

typedef void* chardet_t;
typedef int  (__cdecl *FnCreate) (chardet_t*);
typedef void (__cdecl *FnDestroy)(chardet_t);
typedef int  (__cdecl *FnHandle) (chardet_t, const char*, unsigned int);
typedef int  (__cdecl *FnEnd)    (chardet_t);
typedef int  (__cdecl *FnGet)    (chardet_t, char*, unsigned int);

static FnCreate  cd_create;
static FnDestroy cd_destroy;
static FnHandle  cd_handle;
static FnEnd     cd_end;
static FnGet     cd_get;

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

    cd_create  = (FnCreate) GetProcAddress(h, "chardet_create");
    cd_destroy = (FnDestroy)GetProcAddress(h, "chardet_destroy");
    cd_handle  = (FnHandle) GetProcAddress(h, "chardet_handle_data");
    cd_end     = (FnEnd)    GetProcAddress(h, "chardet_data_end");
    cd_get     = (FnGet)    GetProcAddress(h, "chardet_get_charset");

    if (!cd_create || !cd_destroy || !cd_handle || !cd_end || !cd_get) {
        fprintf(stderr, "Error: missing exports in %s\n", DLL_NAME);
        FreeLibrary(h);
        return NULL;
    }
    return h;
}

static void detect(FILE* fp, const char* label)
{
    static char buf[BUFFER_SIZE];
    char charset[128] = "unknown";
    chardet_t det = NULL;

    if (cd_create(&det) != 0) {
        fprintf(stderr, "Error: chardet_create() failed\n");
        goto done;
    }

    size_t len;
    while ((len = fread(buf, 1, BUFFER_SIZE, fp)) > 0)
        cd_handle(det, buf, (unsigned int)len);

    if (cd_end(det) == 0)
        cd_get(det, charset, sizeof(charset));

    cd_destroy(det);

done:
    if (label)
        printf("%s: %s\n", label, charset);
    else
        printf("%s\n", charset);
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
