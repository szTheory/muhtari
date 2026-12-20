/* The runner's path helpers, moved out of main.c unchanged: UTF-8 strings
   stay byte based in the runner, while every Windows filesystem call crosses
   into UTF-16 without ACP loss. */
#include "path.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <limits.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#endif

#ifdef _WIN32
wchar_t *muhtari__runner_path_to_wide(const char *path)
{
    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    size_t bytes = strlen(path);
    if (bytes >= (size_t)INT_MAX) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    int capacity =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, (int)bytes + 1, NULL, 0);
    if (capacity <= 0 || (size_t)capacity > SIZE_MAX / sizeof(wchar_t)) {
        errno = EINVAL;
        return NULL;
    }
    wchar_t *wide = (wchar_t *)malloc((size_t)capacity * sizeof *wide);
    if (wide == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, (int)bytes + 1, wide, capacity) !=
        capacity) {
        int error = GetLastError();
        free(wide);
        SetLastError((DWORD)error);
        errno = EINVAL;
        return NULL;
    }
    return wide;
}

static int runner_utf8_mode(const char *mode, wchar_t wide[8])
{
    size_t i = 0u;
    for (; mode[i] != '\0' && i + 1u < 8u; i++) {
        if ((unsigned char)mode[i] > 0x7fu)
            return 0;
        wide[i] = (wchar_t)(unsigned char)mode[i];
    }
    if (mode[i] != '\0')
        return 0;
    wide[i] = L'\0';
    return 1;
}

FILE *muhtari__runner_path_open(const char *path, const char *mode)
{
    wchar_t *wide_path = muhtari__runner_path_to_wide(path);
    wchar_t wide_mode[8];
    if (wide_path == NULL)
        return NULL;
    if (!runner_utf8_mode(mode, wide_mode)) {
        free(wide_path);
        errno = EINVAL;
        return NULL;
    }
    FILE *stream = _wfopen(wide_path, wide_mode);
    int error = errno;
    free(wide_path);
    errno = error;
    return stream;
}

int muhtari__runner_path_open_fd(const char *path, int flags, int mode)
{
    wchar_t *wide_path = muhtari__runner_path_to_wide(path);
    if (wide_path == NULL)
        return -1;
    int fd = _wopen(wide_path, flags, mode);
    int error = errno;
    free(wide_path);
    errno = error;
    return fd;
}

int muhtari__runner_path_remove(const char *path)
{
    wchar_t *wide_path = muhtari__runner_path_to_wide(path);
    if (wide_path == NULL)
        return -1;
    int rc = _wremove(wide_path);
    int error = errno;
    free(wide_path);
    errno = error;
    return rc;
}

int muhtari__runner_path_replace(const char *temporary, const char *destination)
{
    wchar_t *wide_temporary = muhtari__runner_path_to_wide(temporary);
    wchar_t *wide_destination = muhtari__runner_path_to_wide(destination);
    if (wide_temporary == NULL || wide_destination == NULL) {
        free(wide_temporary);
        free(wide_destination);
        return -1;
    }
    BOOL replaced = MoveFileExW(wide_temporary, wide_destination,
                                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    int error = (int)GetLastError();
    free(wide_temporary);
    free(wide_destination);
    if (!replaced) {
        SetLastError((DWORD)error);
        errno = EIO;
        return -1;
    }
    return 0;
}
#else
FILE *muhtari__runner_path_open(const char *path, const char *mode)
{
    return fopen(path, mode);
}

int muhtari__runner_path_open_fd(const char *path, int flags, int mode)
{
    return open(path, flags, (mode_t)mode);
}

int muhtari__runner_path_remove(const char *path)
{
    return remove(path);
}

int muhtari__runner_path_replace(const char *temporary, const char *destination)
{
    return rename(temporary, destination);
}
#endif
