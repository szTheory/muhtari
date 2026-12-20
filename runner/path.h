/* The runner's path helpers: UTF-8 paths cross into the platform's file
   calls without ACP loss on Windows. Runner-only; not installed. */
#ifndef MUHTARI_RUNNER_IO_H
#define MUHTARI_RUNNER_IO_H

#include <stdio.h>
#ifdef _WIN32
#include <wchar.h>
#endif

#ifdef _WIN32
/* A new wide copy of the UTF-8 path, or NULL with errno set; the caller
   frees it. */
wchar_t *muhtari__runner_path_to_wide(const char *path);
#endif

/* fopen and open by path. */
FILE *muhtari__runner_path_open(const char *path, const char *mode);
int muhtari__runner_path_open_fd(const char *path, int flags, int mode);

/* remove and rename by path. */
int muhtari__runner_path_remove(const char *path);
int muhtari__runner_path_replace(const char *temporary, const char *destination);

#endif /* MUHTARI_RUNNER_IO_H */
