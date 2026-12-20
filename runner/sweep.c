/* The runner's sweep: one image judged on the shared ladder, the rungs it
   reached and the first reason it stopped, as one escaped line plus a
   summary (docs/local-sweep.md). The ladder itself lives in ladder.c; this
   module owns the read, the two fast-booted instances and the output. */
#include "sweep.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "exit_status.h"
#include "internal.h"
#include "io.h"
#include "ladder.h"
#include "muhtari.h"

/* How an image was judged. */
enum muhtari__sweep_class {
    MUHTARI__SWEEP_CLASS_DONE,
    MUHTARI__SWEEP_CLASS_FAIL,
    MUHTARI__SWEEP_CLASS_REFUSED,
    MUHTARI__SWEEP_CLASS_SKIPPED,
    MUHTARI__SWEEP_CLASS_COUNT
};

/* The run's tallies, in the summary's fixed order. */
struct muhtari__sweep_counts {
    uint64_t files;
    uint64_t classes[MUHTARI__SWEEP_CLASS_COUNT];
    uint64_t rungs[MUHTARI__LADDER_RUNG_COUNT];
};

/* One run's buffers and tallies, allocated once for the whole run: one
   image read buffer, the ladder's first frame and a PAL-sized video buffer
   and an audio buffer per side. */
struct muhtari__sweep_run {
    struct muhtari__sweep_counts counts;
    struct muhtari__ladder_side side[2];
    uint8_t *image;
    uint8_t *first;
    FILE *out;
    int share;
};

/* How reading one path ended. */
enum muhtari__sweep_read {
    MUHTARI__SWEEP_READ_OK,
    MUHTARI__SWEEP_READ_CANNOT_OPEN,
    MUHTARI__SWEEP_READ_NOT_FILE,
    MUHTARI__SWEEP_READ_FAILED
};

#ifdef MUHTARI__SWEEP_MEM_CONTROL
size_t muhtari__sweep_peak_bytes;
size_t muhtari__sweep_live_bytes;
#endif

/* Every sweep allocation goes through here, so the memory control sees the
   read buffers, the run buffers and the core's own allocations. */
static void *sweep_alloc(void *user, size_t size)
{
    (void)user;
    void *ptr = malloc(size);
#ifdef MUHTARI__SWEEP_MEM_CONTROL
    if (ptr != NULL) {
        muhtari__sweep_live_bytes += size;
        if (muhtari__sweep_live_bytes > muhtari__sweep_peak_bytes)
            muhtari__sweep_peak_bytes = muhtari__sweep_live_bytes;
    }
#endif
    return ptr;
}

static void sweep_free(void *user, void *ptr, size_t size)
{
    (void)user;
#ifdef MUHTARI__SWEEP_MEM_CONTROL
    if (ptr != NULL)
        muhtari__sweep_live_bytes -= size;
#else
    (void)size;
#endif
    free(ptr);
}

/* Allocates the run's buffers once. Returns 1, or 0 when any allocation
   fails; the caller frees whatever was made. */
static int sweep_alloc_run(struct muhtari__sweep_run *run)
{
    size_t video_size =
        (size_t)MUHTARI__WIDTH * (size_t)muhtari__timing_for_region(MUHTARI_REGION_PAL).height;
    const uint32_t audio_capacity = 2u * MUHTARI__MAX_AUDIO_SAMPLES;
    size_t audio_bytes = (size_t)audio_capacity * sizeof(int16_t);
    run->image = (uint8_t *)sweep_alloc(NULL, (size_t)MUHTARI_IMAGE_SIZE_MAX + 1u);
    run->first = (uint8_t *)sweep_alloc(NULL, video_size);
    for (int i = 0; i < 2; i++) {
        run->side[i].video = (uint8_t *)sweep_alloc(NULL, video_size);
        run->side[i].audio = (int16_t *)sweep_alloc(NULL, audio_bytes);
        run->side[i].audio_capacity = audio_capacity;
    }
    if (run->image == NULL || run->first == NULL)
        return 0;
    for (int i = 0; i < 2; i++) {
        if (run->side[i].video == NULL || run->side[i].audio == NULL)
            return 0;
    }
    return 1;
}

static void sweep_free_run(struct muhtari__sweep_run *run)
{
    size_t video_size =
        (size_t)MUHTARI__WIDTH * (size_t)muhtari__timing_for_region(MUHTARI_REGION_PAL).height;
    size_t audio_bytes = (size_t)(2u * MUHTARI__MAX_AUDIO_SAMPLES) * sizeof(int16_t);
    sweep_free(NULL, run->image, (size_t)MUHTARI_IMAGE_SIZE_MAX + 1u);
    sweep_free(NULL, run->first, video_size);
    for (int i = 0; i < 2; i++) {
        sweep_free(NULL, run->side[i].video, video_size);
        sweep_free(NULL, run->side[i].audio, audio_bytes);
    }
}

/* Reads one image through a descriptor checked to be a regular file, so a
   FIFO or a device is never read. Reads at most the image cap plus one byte,
   sequentially, and treats a read error as a failure. */
static enum muhtari__sweep_read sweep_read_image(struct muhtari__sweep_run *run, const char *path,
                                                 size_t *out_n)
{
    const size_t cap = (size_t)MUHTARI_IMAGE_SIZE_MAX + 1u;
#ifdef _WIN32
    int fd = muhtari__runner_path_open_fd(path, _O_RDONLY | _O_BINARY, 0);
#else
    int fd = muhtari__runner_path_open_fd(path, O_RDONLY | O_NONBLOCK, 0);
#endif
    if (fd < 0)
        return MUHTARI__SWEEP_READ_CANNOT_OPEN;
#ifdef _WIN32
    struct _stat64 st;
    int regular = _fstat64(fd, &st) == 0 && (st.st_mode & _S_IFMT) == _S_IFREG;
#else
    struct stat st;
    int regular = fstat(fd, &st) == 0 && S_ISREG(st.st_mode);
#endif
    if (!regular) {
#ifdef _WIN32
        (void)_close(fd);
#else
        (void)close(fd);
#endif
        return MUHTARI__SWEEP_READ_NOT_FILE;
    }
#ifdef _WIN32
    FILE *f = _fdopen(fd, "rb");
#else
    FILE *f = fdopen(fd, "rb");
#endif
    if (f == NULL) {
#ifdef _WIN32
        (void)_close(fd);
#else
        (void)close(fd);
#endif
        return MUHTARI__SWEEP_READ_FAILED;
    }
    size_t n = 0u;
    for (;;) {
        size_t got = fread(run->image + n, 1u, cap - n, f);
        if (got == 0u)
            break;
        n += got;
    }
    int unreadable = ferror(f) != 0;
    (void)fclose(f);
    if (unreadable)
        return MUHTARI__SWEEP_READ_FAILED;
    *out_n = n;
    return MUHTARI__SWEEP_READ_OK;
}

/* Creates an instance in *out and fast-boots the image into it, exactly as
   the ladder control does. Returns 0, 1 for a refusal the ladder names (with
   *code set), or 2 for any other create or load fault. */
static int sweep_open(muhtari **out, const uint8_t *image, size_t image_n, const char **code)
{
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = sweep_alloc;
    cfg.allocator.free = sweep_free;
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.image = image;
    media.image_size = image_n;
    *out = NULL;
    muhtari_status st = muhtari_create(&cfg, out);
    int created = st == MUHTARI_STATUS_OK;
    if (st == MUHTARI_STATUS_OK)
        st = muhtari_load(*out, &media);
    if (st == MUHTARI_STATUS_OK)
        return 0;
    if (created) {
        const char *name = muhtari__ladder_refusal_name(st);
        if (name != NULL) {
            *code = name;
            return 1;
        }
    }
    return 2;
}

/* Records a rung the first time the ladder reaches it. */
static void sweep_rung(void *user, enum muhtari__ladder_rung rung)
{
    int *reached = (int *)user;
    reached[rung] = 1;
}

/* Prints path with backslash, newline, carriage return, tab and every other
   control byte escaped, so one image is always one physical line and a name
   cannot inject terminal control. Bytes 0x80 and above pass through. */
static void sweep_print_path(FILE *out, const char *path)
{
    static const char hex[] = "0123456789abcdef";
    for (const unsigned char *p = (const unsigned char *)path; *p != '\0'; p++) {
        switch (*p) {
        case '\\':
            fputs("\\\\", out);
            break;
        case '\n':
            fputs("\\n", out);
            break;
        case '\r':
            fputs("\\r", out);
            break;
        case '\t':
            fputs("\\t", out);
            break;
        default:
            if (*p < 0x20u || *p == 0x7fu) {
                fputc('\\', out);
                fputc('x', out);
                fputc(hex[*p >> 4], out);
                fputc(hex[*p & 0x0fu], out);
            } else {
                fputc((int)*p, out);
            }
        }
    }
}

/* Prints the reached rung names in enum order joined by '+', or '-' when
   none was reached. */
static void sweep_print_rungs(FILE *out, const int *reached)
{
    const char *separator = "";
    for (int r = 0; r < MUHTARI__LADDER_RUNG_COUNT; r++) {
        if (reached[r]) {
            fprintf(out, "%s%s", separator,
                    muhtari__ladder_rung_name((enum muhtari__ladder_rung)r));
            separator = "+";
        }
    }
    if (separator[0] == '\0')
        fputs("-", out);
}

/* The class token. The done token is the shared ladder's own stop name, so
   this module holds no rung, stop or refusal literal. */
static const char *sweep_class_name(enum muhtari__sweep_class cls)
{
    switch (cls) {
    case MUHTARI__SWEEP_CLASS_DONE:
        return muhtari__ladder_stop_name(MUHTARI__LADDER_STOP_DONE);
    case MUHTARI__SWEEP_CLASS_FAIL:
        return "fail";
    case MUHTARI__SWEEP_CLASS_REFUSED:
        return "refused";
    case MUHTARI__SWEEP_CLASS_SKIPPED:
        return "skipped";
    case MUHTARI__SWEEP_CLASS_COUNT:
        break;
    }
    return "";
}

static void sweep_print_image(const struct muhtari__sweep_run *run, enum muhtari__sweep_class cls,
                              const char *reason, const int *reached, const char *path)
{
    fprintf(run->out, "image %s ", sweep_class_name(cls));
    sweep_print_rungs(run->out, reached);
    fprintf(run->out, " %s path ", reason);
    sweep_print_path(run->out, path);
    fputc('\n', run->out);
    (void)fflush(run->out);
}

/* Prints the summary, flushing after each line so a redirected reader sees
   progress before the run ends. */
static void sweep_print_summary(const struct muhtari__sweep_run *run)
{
    const struct muhtari__sweep_counts *c = &run->counts;
    fprintf(run->out, "sweep: %llu files: %llu %s, %llu fail, %llu refused, %llu skipped\n",
            (unsigned long long)c->files, (unsigned long long)c->classes[MUHTARI__SWEEP_CLASS_DONE],
            muhtari__ladder_stop_name(MUHTARI__LADDER_STOP_DONE),
            (unsigned long long)c->classes[MUHTARI__SWEEP_CLASS_FAIL],
            (unsigned long long)c->classes[MUHTARI__SWEEP_CLASS_REFUSED],
            (unsigned long long)c->classes[MUHTARI__SWEEP_CLASS_SKIPPED]);
    (void)fflush(run->out);
    fprintf(run->out, "sweep: rungs %s=%llu %s=%llu %s=%llu %s=%llu %s=%llu\n",
            muhtari__ladder_rung_name(MUHTARI__LADDER_RUNG_LOADS),
            (unsigned long long)c->rungs[MUHTARI__LADDER_RUNG_LOADS],
            muhtari__ladder_rung_name(MUHTARI__LADDER_RUNG_DRAWS),
            (unsigned long long)c->rungs[MUHTARI__LADDER_RUNG_DRAWS],
            muhtari__ladder_rung_name(MUHTARI__LADDER_RUNG_CHANGES),
            (unsigned long long)c->rungs[MUHTARI__LADDER_RUNG_CHANGES],
            muhtari__ladder_rung_name(MUHTARI__LADDER_RUNG_SOUND),
            (unsigned long long)c->rungs[MUHTARI__LADDER_RUNG_SOUND],
            muhtari__ladder_rung_name(MUHTARI__LADDER_RUNG_RESPONDS),
            (unsigned long long)c->rungs[MUHTARI__LADDER_RUNG_RESPONDS]);
    (void)fflush(run->out);
}

/* Destroys both instances, which muhtari_destroy accepts as NULL. */
static void sweep_destroy(struct muhtari__sweep_run *run)
{
    for (int i = 0; i < 2; i++) {
        muhtari_destroy(run->side[i].m);
        run->side[i].m = NULL;
    }
}

/* Judges one image and fills *cls, *reason and the reached rung array.
   Returns -1 when the path cannot be opened; the caller reports that
   without an image line. */
static int sweep_judge(struct muhtari__sweep_run *run, const char *path,
                       enum muhtari__sweep_class *cls, const char **reason, int *reached)
{
    size_t image_n = 0u;
    enum muhtari__sweep_read read = sweep_read_image(run, path, &image_n);
    if (read == MUHTARI__SWEEP_READ_CANNOT_OPEN)
        return -1;
    if (read == MUHTARI__SWEEP_READ_NOT_FILE) {
        *cls = MUHTARI__SWEEP_CLASS_SKIPPED;
        *reason = "not-a-file";
        return 0;
    }
    if (read == MUHTARI__SWEEP_READ_FAILED) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = "unreadable";
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        const char *code = NULL;
        int opened = sweep_open(&run->side[i].m, run->image, image_n, &code);
        if (opened != 0) {
            *cls = opened == 1 ? MUHTARI__SWEEP_CLASS_REFUSED : MUHTARI__SWEEP_CLASS_FAIL;
            *reason = opened == 1 ? code : "setup-error";
            sweep_destroy(run);
            return 0;
        }
    }
    muhtari_info info;
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    if (muhtari_get_info(run->side[0].m, &info) != MUHTARI_STATUS_OK || info.width == 0u ||
        info.height == 0u) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = "setup-error";
        sweep_destroy(run);
        return 0;
    }
    size_t frame_bytes = (size_t)info.width * info.height;
    uint64_t frame = 0u;
    muhtari_status frame_status = MUHTARI_STATUS_OK;
    enum muhtari__ladder_stop stop = muhtari__ladder_climb(
        run->side, run->first, frame_bytes, sweep_rung, reached, &frame, &frame_status);
    sweep_destroy(run);
    if (stop == MUHTARI__LADDER_STOP_FRAME_ERROR || stop == MUHTARI__LADDER_STOP_INPUT_ERROR) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = muhtari__ladder_stop_name(stop);
    } else {
        *cls = MUHTARI__SWEEP_CLASS_DONE;
        *reason = "-";
    }
    return 0;
}

/* A failure is 1, a refusal 77, a pass 0; a skipped entry never changes the
   status. */
static int sweep_exit_status(enum muhtari__sweep_class cls)
{
    switch (cls) {
    case MUHTARI__SWEEP_CLASS_DONE:
    case MUHTARI__SWEEP_CLASS_SKIPPED:
        return MUHTARI__EXIT_DONE;
    case MUHTARI__SWEEP_CLASS_REFUSED:
        return MUHTARI__EXIT_REFUSED;
    case MUHTARI__SWEEP_CLASS_FAIL:
        return MUHTARI__EXIT_FAILURE;
    case MUHTARI__SWEEP_CLASS_COUNT:
        break;
    }
    return MUHTARI__EXIT_FAILURE;
}

int muhtari__sweep_run(const char *path, int share, FILE *out)
{
    struct muhtari__sweep_run run;
    memset(&run, 0, sizeof run);
    run.out = out;
    run.share = share;
    if (!sweep_alloc_run(&run)) {
        fprintf(stderr, "muhtari-run: out of memory\n");
        sweep_free_run(&run);
        return MUHTARI__EXIT_FAILURE;
    }
    enum muhtari__sweep_class cls = MUHTARI__SWEEP_CLASS_FAIL;
    const char *reason = "setup-error";
    int reached[MUHTARI__LADDER_RUNG_COUNT] = {0};
    if (sweep_judge(&run, path, &cls, &reason, reached) < 0) {
        if (run.share != 0)
            fprintf(stderr, "muhtari-run: cannot open\n");
        else
            fprintf(stderr, "muhtari-run: %s: cannot open\n", path);
        sweep_free_run(&run);
        return MUHTARI__EXIT_FAILURE;
    }
    run.counts.files++;
    run.counts.classes[cls]++;
    for (int r = 0; r < MUHTARI__LADDER_RUNG_COUNT; r++) {
        if (reached[r])
            run.counts.rungs[r]++;
    }
    if (run.share == 0)
        sweep_print_image(&run, cls, reason, reached, path);
    sweep_print_summary(&run);
    sweep_free_run(&run);
    return sweep_exit_status(cls);
}
