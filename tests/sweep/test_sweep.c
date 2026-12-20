/* The sweep's bounds control: a directory of jammed images and a directory of
   hostile files both terminate, peak memory stays under the cap, live bytes
   return to zero, and the entry list refuses to cross either name cap. It
   writes its own fixtures under the work directory it is given, so it runs on
   every native lane and under the emulator on the be32 lane. */
#include "sweep.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "muhtari.h"

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#define JAM_SIZE 16384u

static int make_dir(const char *path)
{
#ifdef _WIN32
    int rc = _mkdir(path);
#else
    int rc = mkdir(path, 0777);
#endif
    return rc == 0 || errno == EEXIST ? 0 : -1;
}

/* Writes a 16 KiB headerless image whose reset vector points at a JAM, so a
   frame returns quickly instead of running the cartridge forever. */
static int write_jammed(const char *path)
{
    unsigned char image[JAM_SIZE];
    memset(image, 0, sizeof image);
    image[0] = 0x02u; /* JAM */
    image[JAM_SIZE - 8u] = 0xFFu;
    image[JAM_SIZE - 7u] = 0xC7u;
    image[JAM_SIZE - 4u] = 0x00u;
    image[JAM_SIZE - 3u] = 0xC0u;
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return -1;
    size_t written = fwrite(image, 1u, sizeof image, file);
    int closed = fclose(file);
    return written == sizeof image && closed == 0 ? 0 : -1;
}

/* Writes count zero bytes, in chunks so a large file needs no large buffer. */
static int write_zeros(const char *path, size_t count)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return -1;
    unsigned char chunk[4096];
    memset(chunk, 0, sizeof chunk);
    while (count > 0u) {
        size_t take = count < sizeof chunk ? count : sizeof chunk;
        if (fwrite(chunk, 1u, take, file) != take) {
            (void)fclose(file);
            return -1;
        }
        count -= take;
    }
    return fclose(file) == 0 ? 0 : -1;
}

static int write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return -1;
    size_t length = strlen(text);
    size_t written = fwrite(text, 1u, length, file);
    int closed = fclose(file);
    return written == length && closed == 0 ? 0 : -1;
}

/* Runs one sweep over path with a temporary output stream. */
static int sweep(const char *path, int *status)
{
    FILE *out = tmpfile();
    if (out == NULL)
        return -1;
    *status = muhtari__sweep_run(path, 0, out);
    (void)fclose(out);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: muhtari-test-sweep WORK\n");
        return 2;
    }
    const char *work = argv[1];
    char jammed[4096], hostile[4096], path[4096];
    if (snprintf(jammed, sizeof jammed, "%s/jammed", work) >= (int)sizeof jammed ||
        snprintf(hostile, sizeof hostile, "%s/hostile", work) >= (int)sizeof hostile) {
        fprintf(stderr, "muhtari-test-sweep: work path is too long\n");
        return 1;
    }
    if (make_dir(work) != 0 || make_dir(jammed) != 0 || make_dir(hostile) != 0) {
        fprintf(stderr, "muhtari-test-sweep: cannot create the work directories: %s\n",
                strerror(errno));
        return 1;
    }

    /* A jammed collection terminates, and memory is constant per image. */
    for (int i = 0; i < 8; i++) {
        if (snprintf(path, sizeof path, "%s/img%d.a78", jammed, i) >= (int)sizeof path ||
            write_jammed(path) != 0) {
            fprintf(stderr, "muhtari-test-sweep: cannot write a jammed image\n");
            return 1;
        }
    }
    int status = 0;
    if (sweep(jammed, &status) != 0) {
        fprintf(stderr, "muhtari-test-sweep: cannot open a temporary stream\n");
        return 1;
    }
    if (status != 0) {
        fprintf(stderr, "muhtari-test-sweep: the jammed sweep exited %d, not 0\n", status);
        return 1;
    }
    if (muhtari__sweep_peak_bytes > 8u * 1024u * 1024u) {
        fprintf(stderr, "muhtari-test-sweep: peak %zu bytes is above 8 MiB\n",
                muhtari__sweep_peak_bytes);
        return 1;
    }
    if (muhtari__sweep_live_bytes != 0u) {
        fprintf(stderr, "muhtari-test-sweep: %zu bytes live after the jammed sweep\n",
                muhtari__sweep_live_bytes);
        return 1;
    }

    /* An oversized file and a text file are refused, and memory returns to
       zero. */
    if (snprintf(path, sizeof path, "%s/oversized", hostile) >= (int)sizeof path ||
        write_zeros(path, (size_t)MUHTARI_IMAGE_SIZE_MAX + 1u) != 0) {
        fprintf(stderr, "muhtari-test-sweep: cannot write the oversized file\n");
        return 1;
    }
    if (snprintf(path, sizeof path, "%s/notes.txt", hostile) >= (int)sizeof path ||
        write_text(path, "not an image\n") != 0) {
        fprintf(stderr, "muhtari-test-sweep: cannot write the text file\n");
        return 1;
    }
    if (sweep(hostile, &status) != 0) {
        fprintf(stderr, "muhtari-test-sweep: cannot open a temporary stream\n");
        return 1;
    }
    if (status != 77) {
        fprintf(stderr, "muhtari-test-sweep: the hostile sweep exited %d, not 77\n", status);
        return 1;
    }
    if (muhtari__sweep_live_bytes != 0u) {
        fprintf(stderr, "muhtari-test-sweep: %zu bytes live after the hostile sweep\n",
                muhtari__sweep_live_bytes);
        return 1;
    }

    /* The entry count cap: 65,536 names succeed and the 65,537th is refused. */
    struct muhtari__sweep_entries entries;
    muhtari__sweep_entries_init(&entries);
    char name[32];
    for (size_t i = 0; i < 65536u; i++) {
        if (snprintf(name, sizeof name, "e%zu", i) >= (int)sizeof name ||
            muhtari__sweep_entry_append(&entries, name) != 0) {
            fprintf(stderr, "muhtari-test-sweep: entry %zu was refused below the cap\n", i);
            muhtari__sweep_entries_free(&entries);
            return 1;
        }
    }
    if (muhtari__sweep_entry_append(&entries, "overflow") != -1) {
        fprintf(stderr, "muhtari-test-sweep: the 65,537th entry was accepted\n");
        muhtari__sweep_entries_free(&entries);
        return 1;
    }
    muhtari__sweep_entries_free(&entries);

    /* The name-byte cap: a single name above 16 MiB is refused. */
    muhtari__sweep_entries_init(&entries);
    size_t big = (size_t)MUHTARI__SWEEP_MAX_NAME_BYTES + 1u;
    char *long_name = (char *)malloc(big + 1u);
    if (long_name == NULL) {
        fprintf(stderr, "muhtari-test-sweep: cannot allocate the long name\n");
        return 1;
    }
    memset(long_name, 'a', big);
    long_name[big] = '\0';
    int appended = muhtari__sweep_entry_append(&entries, long_name);
    free(long_name);
    muhtari__sweep_entries_free(&entries);
    if (appended != -1) {
        fprintf(stderr, "muhtari-test-sweep: a name above 16 MiB was accepted\n");
        return 1;
    }
    if (muhtari__sweep_live_bytes != 0u) {
        fprintf(stderr, "muhtari-test-sweep: %zu bytes live after the cap checks\n",
                muhtari__sweep_live_bytes);
        return 1;
    }

    printf("muhtari-test-sweep: ok\n");
    return 0;
}
