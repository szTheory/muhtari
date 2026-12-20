/* The runner's sweep: one image, or a whole directory, judged on the shared
   ladder, the rungs reached and the first reason each stopped, as one escaped
   line per image plus a summary (docs/local-sweep.md). The ladder itself lives
   in ladder.c; this module owns the walk, the read, the two fast-booted
   instances and the output. */
#include "sweep.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "exit_status.h"
#include "internal.h"
#include "io.h"
#include "ladder.h"
#include "muhtari.h"
#include "stop.h"

/* How an image was judged. */
enum muhtari__sweep_class {
    MUHTARI__SWEEP_CLASS_DONE,
    MUHTARI__SWEEP_CLASS_FAIL,
    MUHTARI__SWEEP_CLASS_REFUSED,
    MUHTARI__SWEEP_CLASS_SKIPPED,
    MUHTARI__SWEEP_CLASS_COUNT
};

/* The reasons a summary line counts, in the fixed order it prints them. The
   ladder's own stop and refusal names come from its accessors, so this module
   holds only the walk's skip codes and the two setup faults as literals. */
enum muhtari__sweep_reason {
    MUHTARI__SWEEP_REASON_LINK,
    MUHTARI__SWEEP_REASON_NOT_A_FILE,
    MUHTARI__SWEEP_REASON_ARCHIVE,
    MUHTARI__SWEEP_REASON_UNREADABLE,
    MUHTARI__SWEEP_REASON_SETUP_ERROR,
    MUHTARI__SWEEP_REASON_FRAME_ERROR,
    MUHTARI__SWEEP_REASON_INPUT_ERROR,
    MUHTARI__SWEEP_REASON_INVALID_IMAGE,
    MUHTARI__SWEEP_REASON_TRUNCATED_IMAGE,
    MUHTARI__SWEEP_REASON_UNSUPPORTED_SIZE,
    MUHTARI__SWEEP_REASON_UNSUPPORTED_2600,
    MUHTARI__SWEEP_REASON_UNSUPPORTED_BOARD,
    MUHTARI__SWEEP_REASON_UNSUPPORTED_REGION,
    MUHTARI__SWEEP_REASON_UNSUPPORTED_DEVICE,
    MUHTARI__SWEEP_REASON_COUNT
};

/* The run's tallies, in the summary's fixed order. */
struct muhtari__sweep_counts {
    uint64_t files;
    uint64_t classes[MUHTARI__SWEEP_CLASS_COUNT];
    uint64_t directories_unread;
    uint64_t rungs[MUHTARI__LADDER_RUNG_COUNT];
    uint64_t reasons[MUHTARI__SWEEP_REASON_COUNT];
};

/* One run's buffers and tallies, allocated once for the whole run: one
   image read buffer, the ladder's first frame and a PAL-sized video buffer
   and an audio buffer per side, plus the sorted walk output. */
struct muhtari__sweep_run {
    struct muhtari__sweep_counts counts;
    struct muhtari__sweep_entries entries;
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

/* What a walked entry is, decided before it is judged. */
enum sweep_entry_kind {
    SWEEP_ENTRY_REGULAR,
    SWEEP_ENTRY_LINK,
    SWEEP_ENTRY_NOT_FILE,
    SWEEP_ENTRY_ARCHIVE,
    SWEEP_ENTRY_UNREADABLE
};

#ifdef MUHTARI__SWEEP_MEM_CONTROL
size_t muhtari__sweep_peak_bytes;
size_t muhtari__sweep_live_bytes;
#endif

/* Every sweep allocation goes through here, so the memory control sees the
   read buffers, the run buffers, the walk list and the core's own
   allocations. */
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

void muhtari__sweep_entries_init(struct muhtari__sweep_entries *entries)
{
    memset(entries, 0, sizeof *entries);
}

void muhtari__sweep_entries_free(struct muhtari__sweep_entries *entries)
{
    for (size_t i = 0; i < entries->count; i++) {
        size_t size = strlen(entries->items[i]) + 1u;
        sweep_free(NULL, entries->items[i], size);
    }
    if (entries->items != NULL)
        sweep_free(NULL, entries->items, entries->capacity * sizeof(char *));
    memset(entries, 0, sizeof *entries);
}

int muhtari__sweep_entry_append(struct muhtari__sweep_entries *entries, const char *name)
{
    size_t length = strlen(name);
    if (entries->count >= (size_t)MUHTARI__SWEEP_MAX_ENTRIES)
        return -1;
    if (entries->name_bytes > (size_t)MUHTARI__SWEEP_MAX_NAME_BYTES ||
        length > (size_t)MUHTARI__SWEEP_MAX_NAME_BYTES - entries->name_bytes)
        return -1;
    if (entries->count == entries->capacity) {
        size_t capacity = entries->capacity == 0u ? 16u : entries->capacity * 2u;
        char **items = sweep_alloc(NULL, capacity * sizeof(char *));
        if (items == NULL)
            return -1;
        if (entries->items != NULL) {
            memcpy(items, entries->items, entries->count * sizeof(char *));
            sweep_free(NULL, entries->items, entries->capacity * sizeof(char *));
        }
        entries->items = items;
        entries->capacity = capacity;
    }
    char *copy = sweep_alloc(NULL, length + 1u);
    if (copy == NULL)
        return -1;
    memcpy(copy, name, length + 1u);
    entries->items[entries->count++] = copy;
    entries->name_bytes += length;
    return 0;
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
    muhtari__sweep_entries_free(&run->entries);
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
   *refusal set), or 2 for any other create or load fault. */
static int sweep_open(muhtari **out, const uint8_t *image, size_t image_n, muhtari_status *refusal)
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
            *refusal = st;
            return 1;
        }
    }
    return 2;
}

/* The refusal status a reasoned refusal came from, as the reason enum. */
static enum muhtari__sweep_reason sweep_reason_from_status(muhtari_status st)
{
    switch (st) {
    case MUHTARI_STATUS_ERR_INVALID_IMAGE:
        return MUHTARI__SWEEP_REASON_INVALID_IMAGE;
    case MUHTARI_STATUS_ERR_TRUNCATED_IMAGE:
        return MUHTARI__SWEEP_REASON_TRUNCATED_IMAGE;
    case MUHTARI_STATUS_ERR_UNSUPPORTED_SIZE:
        return MUHTARI__SWEEP_REASON_UNSUPPORTED_SIZE;
    case MUHTARI_STATUS_ERR_UNSUPPORTED_2600:
        return MUHTARI__SWEEP_REASON_UNSUPPORTED_2600;
    case MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD:
        return MUHTARI__SWEEP_REASON_UNSUPPORTED_BOARD;
    case MUHTARI_STATUS_ERR_UNSUPPORTED_REGION:
        return MUHTARI__SWEEP_REASON_UNSUPPORTED_REGION;
    case MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE:
        return MUHTARI__SWEEP_REASON_UNSUPPORTED_DEVICE;
    default:
        return MUHTARI__SWEEP_REASON_SETUP_ERROR;
    }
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

/* The reason code a summary line prints. The ladder's stop and refusal codes
   come from its accessors; only the walk's skips and the setup faults are
   literals here. */
static const char *sweep_reason_name(enum muhtari__sweep_reason reason)
{
    switch (reason) {
    case MUHTARI__SWEEP_REASON_LINK:
        return "link";
    case MUHTARI__SWEEP_REASON_NOT_A_FILE:
        return "not-a-file";
    case MUHTARI__SWEEP_REASON_ARCHIVE:
        return "archive";
    case MUHTARI__SWEEP_REASON_UNREADABLE:
        return "unreadable";
    case MUHTARI__SWEEP_REASON_SETUP_ERROR:
        return "setup-error";
    case MUHTARI__SWEEP_REASON_FRAME_ERROR:
        return muhtari__ladder_stop_name(MUHTARI__LADDER_STOP_FRAME_ERROR);
    case MUHTARI__SWEEP_REASON_INPUT_ERROR:
        return muhtari__ladder_stop_name(MUHTARI__LADDER_STOP_INPUT_ERROR);
    case MUHTARI__SWEEP_REASON_INVALID_IMAGE:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_INVALID_IMAGE);
    case MUHTARI__SWEEP_REASON_TRUNCATED_IMAGE:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_TRUNCATED_IMAGE);
    case MUHTARI__SWEEP_REASON_UNSUPPORTED_SIZE:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_UNSUPPORTED_SIZE);
    case MUHTARI__SWEEP_REASON_UNSUPPORTED_2600:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_UNSUPPORTED_2600);
    case MUHTARI__SWEEP_REASON_UNSUPPORTED_BOARD:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
    case MUHTARI__SWEEP_REASON_UNSUPPORTED_REGION:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_UNSUPPORTED_REGION);
    case MUHTARI__SWEEP_REASON_UNSUPPORTED_DEVICE:
        return muhtari__ladder_refusal_name(MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    case MUHTARI__SWEEP_REASON_COUNT:
        break;
    }
    return "";
}

static void sweep_print_image(const struct muhtari__sweep_run *run, enum muhtari__sweep_class cls,
                              enum muhtari__sweep_reason reason, const int *reached,
                              const char *path)
{
    fprintf(run->out, "image %s ", sweep_class_name(cls));
    sweep_print_rungs(run->out, reached);
    fputs(" ", run->out);
    if (cls == MUHTARI__SWEEP_CLASS_DONE)
        fputs("-", run->out);
    else
        fputs(sweep_reason_name(reason), run->out);
    fputs(" path ", run->out);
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
    if (c->directories_unread != 0u) {
        fprintf(run->out, "sweep: %llu directories unread\n",
                (unsigned long long)c->directories_unread);
        (void)fflush(run->out);
    }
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
    for (int r = 0; r < MUHTARI__SWEEP_REASON_COUNT; r++) {
        if (c->reasons[r] != 0u) {
            fprintf(run->out, "sweep: reason %s: %llu\n",
                    sweep_reason_name((enum muhtari__sweep_reason)r),
                    (unsigned long long)c->reasons[r]);
            (void)fflush(run->out);
        }
    }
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
                       enum muhtari__sweep_class *cls, enum muhtari__sweep_reason *reason,
                       int *reached)
{
    size_t image_n = 0u;
    enum muhtari__sweep_read read = sweep_read_image(run, path, &image_n);
    if (read == MUHTARI__SWEEP_READ_CANNOT_OPEN)
        return -1;
    if (read == MUHTARI__SWEEP_READ_NOT_FILE) {
        *cls = MUHTARI__SWEEP_CLASS_SKIPPED;
        *reason = MUHTARI__SWEEP_REASON_NOT_A_FILE;
        return 0;
    }
    if (read == MUHTARI__SWEEP_READ_FAILED) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = MUHTARI__SWEEP_REASON_UNREADABLE;
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        muhtari_status refusal = MUHTARI_STATUS_OK;
        int opened = sweep_open(&run->side[i].m, run->image, image_n, &refusal);
        if (opened != 0) {
            *cls = opened == 1 ? MUHTARI__SWEEP_CLASS_REFUSED : MUHTARI__SWEEP_CLASS_FAIL;
            *reason =
                opened == 1 ? sweep_reason_from_status(refusal) : MUHTARI__SWEEP_REASON_SETUP_ERROR;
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
        *reason = MUHTARI__SWEEP_REASON_SETUP_ERROR;
        sweep_destroy(run);
        return 0;
    }
    size_t frame_bytes = (size_t)info.width * info.height;
    uint64_t frame = 0u;
    muhtari_status frame_status = MUHTARI_STATUS_OK;
    enum muhtari__ladder_stop stop = muhtari__ladder_climb(
        run->side, run->first, frame_bytes, sweep_rung, reached, &frame, &frame_status);
    sweep_destroy(run);
    if (stop == MUHTARI__LADDER_STOP_FRAME_ERROR) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = MUHTARI__SWEEP_REASON_FRAME_ERROR;
    } else if (stop == MUHTARI__LADDER_STOP_INPUT_ERROR) {
        *cls = MUHTARI__SWEEP_CLASS_FAIL;
        *reason = MUHTARI__SWEEP_REASON_INPUT_ERROR;
    } else {
        *cls = MUHTARI__SWEEP_CLASS_DONE;
        *reason = MUHTARI__SWEEP_REASON_COUNT;
    }
    return 0;
}

/* Adds one judged entry to the tallies. A skipped entry never reaches a rung
   and never carries a done reason. */
static void sweep_record(struct muhtari__sweep_run *run, enum muhtari__sweep_class cls,
                         enum muhtari__sweep_reason reason, const int *reached)
{
    run->counts.files++;
    run->counts.classes[cls]++;
    if (cls != MUHTARI__SWEEP_CLASS_DONE)
        run->counts.reasons[reason]++;
    for (int r = 0; r < MUHTARI__LADDER_RUNG_COUNT; r++) {
        if (reached[r])
            run->counts.rungs[r]++;
    }
}

/* A failure is 1, a refusal 77, a pass 0; a skipped entry never changes the
   status. */
static int sweep_status(const struct muhtari__sweep_counts *counts)
{
    if (counts->classes[MUHTARI__SWEEP_CLASS_FAIL] != 0u)
        return MUHTARI__EXIT_FAILURE;
    if (counts->classes[MUHTARI__SWEEP_CLASS_REFUSED] != 0u)
        return MUHTARI__EXIT_REFUSED;
    return MUHTARI__EXIT_DONE;
}

/* Joins a and b with sep, adding it only when a does not already end in '/'
   or '\\'. Sets *size to the allocation's byte count, for sweep_free. */
static char *sweep_path_join_sep(const char *a, const char *b, char sep, size_t *size)
{
    size_t al = strlen(a), bl = strlen(b);
    int separator = al > 0u && a[al - 1u] != '/' && a[al - 1u] != '\\';
    size_t length = al + (size_t)separator + bl + 1u;
    char *path = sweep_alloc(NULL, length);
    *size = 0u;
    if (path == NULL)
        return NULL;
    memcpy(path, a, al);
    size_t offset = al;
    if (separator)
        path[offset++] = sep;
    memcpy(path + offset, b, bl + 1u);
    *size = length;
    return path;
}

/* Joins a and b into the relative or display path: '/' joins every platform's
   components, so the output and its order are the same everywhere. */
static char *sweep_path_join(const char *a, const char *b, size_t *size)
{
    return sweep_path_join_sep(a, b, '/', size);
}

/* Joins a and b into a filesystem path. On Windows it uses '\\' and turns any
   '/' in a into '\\', because an extended-length root (\\?\C:\...) rejects
   '/', so its children must be built with '\\' too. */
static char *sweep_fs_path_join(const char *a, const char *b, size_t *size)
{
#ifdef _WIN32
    char *path = sweep_path_join_sep(a, b, '\\', size);
    if (path != NULL) {
        for (char *p = path; *p != '\0'; p++) {
            if (*p == '/')
                *p = '\\';
        }
    }
    return path;
#else
    return sweep_path_join_sep(a, b, '/', size);
#endif
}

/* Whether name ends in suffix, folding ASCII case. */
static int sweep_ends_with_ci(const char *name, const char *suffix)
{
    size_t nl = strlen(name), sl = strlen(suffix);
    if (nl < sl)
        return 0;
    for (size_t i = 0; i < sl; i++) {
        char a = name[nl - sl + i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b)
            return 0;
    }
    return 1;
}

/* A .zip or .7z, whatever its case, is skipped without being opened. */
static int sweep_name_is_archive(const char *name)
{
    return sweep_ends_with_ci(name, ".zip") || sweep_ends_with_ci(name, ".7z");
}

/* What a walked entry is. A symlink is never followed; an archive is never
   opened; a non-regular entry is never opened. */
static enum sweep_entry_kind sweep_classify(const char *full, const char *relative)
{
#ifdef _WIN32
    wchar_t *wide = muhtari__runner_path_to_wide(full);
    if (wide == NULL)
        return SWEEP_ENTRY_UNREADABLE;
    DWORD attributes = GetFileAttributesW(wide);
    free(wide);
    if (attributes == INVALID_FILE_ATTRIBUTES)
        return SWEEP_ENTRY_UNREADABLE;
    if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u)
        return SWEEP_ENTRY_LINK;
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u)
        return SWEEP_ENTRY_NOT_FILE;
#else
    struct stat st;
    if (lstat(full, &st) != 0)
        return SWEEP_ENTRY_UNREADABLE;
    if (S_ISLNK(st.st_mode))
        return SWEEP_ENTRY_LINK;
    if (!S_ISREG(st.st_mode))
        return SWEEP_ENTRY_NOT_FILE;
#endif
    if (sweep_name_is_archive(relative))
        return SWEEP_ENTRY_ARCHIVE;
    return SWEEP_ENTRY_REGULAR;
}

/* Sorts the walk output by the relative path bytes; '/' joins every platform's
   components, so the order is the same everywhere. */
static int sweep_compare_entry(const void *a, const void *b)
{
    const char *const *left = (const char *const *)a;
    const char *const *right = (const char *const *)b;
    return strcmp(*left, *right);
}

#ifdef _WIN32
/* Converts one wide directory-entry name to UTF-8, or NULL when it cannot be
   represented. */
static char *sweep_wide_to_utf8(const wchar_t *wide)
{
    int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, -1, NULL, 0, NULL, NULL);
    if (bytes <= 0)
        return NULL;
    char *text = (char *)malloc((size_t)bytes);
    if (text == NULL)
        return NULL;
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, -1, text, bytes, NULL, NULL) !=
        bytes) {
        free(text);
        return NULL;
    }
    return text;
}

/* The Windows walk: FindFirstFileW over each directory, a reparse point never
   followed. Returns -1 only when the root itself cannot be listed. */
static int sweep_walk_windows(struct muhtari__sweep_run *run, const char *dir_path,
                              const char *prefix, int is_root, int *overflow)
{
    wchar_t *wide_dir = muhtari__runner_path_to_wide(dir_path);
    if (wide_dir == NULL) {
        if (is_root)
            return -1;
        run->counts.directories_unread++;
        return 0;
    }
    size_t wide_length = wcslen(wide_dir);
    wchar_t *pattern = (wchar_t *)malloc((wide_length + 3u) * sizeof(wchar_t));
    if (pattern == NULL) {
        free(wide_dir);
        if (is_root)
            return -1;
        run->counts.directories_unread++;
        return 0;
    }
    memcpy(pattern, wide_dir, wide_length * sizeof(wchar_t));
    pattern[wide_length] = L'\\';
    pattern[wide_length + 1u] = L'*';
    pattern[wide_length + 2u] = L'\0';
    free(wide_dir);
    WIN32_FIND_DATAW found;
    HANDLE handle = FindFirstFileW(pattern, &found);
    free(pattern);
    if (handle == INVALID_HANDLE_VALUE) {
        if (is_root)
            return -1;
        run->counts.directories_unread++;
        return 0;
    }
    do {
        if (wcscmp(found.cFileName, L".") == 0 || wcscmp(found.cFileName, L"..") == 0)
            continue;
        char *name = sweep_wide_to_utf8(found.cFileName);
        if (name == NULL) {
            run->counts.files++;
            run->counts.classes[MUHTARI__SWEEP_CLASS_SKIPPED]++;
            run->counts.reasons[MUHTARI__SWEEP_REASON_UNREADABLE]++;
            continue;
        }
        size_t rel_size = 0u, full_size = 0u;
        char *child_rel = sweep_path_join(prefix, name, &rel_size);
        char *child_full = sweep_fs_path_join(dir_path, name, &full_size);
        free(name);
        if (child_rel == NULL || child_full == NULL) {
            sweep_free(NULL, child_rel, rel_size);
            sweep_free(NULL, child_full, full_size);
            *overflow = 1;
            break;
        }
        int directory = (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
        int reparse = (found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u;
        if (directory && !reparse) {
            (void)sweep_walk_windows(run, child_full, child_rel, 0, overflow);
        } else if (muhtari__sweep_entry_append(&run->entries, child_rel) < 0) {
            *overflow = 1;
        }
        sweep_free(NULL, child_rel, rel_size);
        sweep_free(NULL, child_full, full_size);
        if (*overflow)
            break;
    } while (FindNextFileW(handle, &found));
    FindClose(handle);
    return 0;
}
#else
/* The POSIX walk: opendir/readdir/lstat over each directory, a symlink never
   followed. Returns -1 only when the root itself cannot be listed. */
static int sweep_walk_posix(struct muhtari__sweep_run *run, const char *dir_path,
                            const char *prefix, int is_root, int *overflow)
{
    DIR *dir = opendir(dir_path);
    if (dir == NULL) {
        if (is_root)
            return -1;
        run->counts.directories_unread++;
        return 0;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        size_t rel_size = 0u, full_size = 0u;
        char *child_rel = sweep_path_join(prefix, entry->d_name, &rel_size);
        char *child_full = sweep_fs_path_join(dir_path, entry->d_name, &full_size);
        if (child_rel == NULL || child_full == NULL) {
            sweep_free(NULL, child_rel, rel_size);
            sweep_free(NULL, child_full, full_size);
            *overflow = 1;
            break;
        }
        struct stat st;
        if (lstat(child_full, &st) == 0 && S_ISDIR(st.st_mode)) {
            (void)sweep_walk_posix(run, child_full, child_rel, 0, overflow);
        } else if (muhtari__sweep_entry_append(&run->entries, child_rel) < 0) {
            *overflow = 1;
        }
        sweep_free(NULL, child_rel, rel_size);
        sweep_free(NULL, child_full, full_size);
        if (*overflow)
            break;
    }
    closedir(dir);
    return 0;
}
#endif

/* Whether PATH names a directory. 1 yes, 0 no; a failure reads as no, so the
   single-image path reports the missing root. */
static int sweep_path_is_directory(const char *path)
{
#ifdef _WIN32
    wchar_t *wide = muhtari__runner_path_to_wide(path);
    if (wide == NULL)
        return 0;
    DWORD attributes = GetFileAttributesW(wide);
    free(wide);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

/* Judges one image in single-image mode. A path that cannot be opened prints
   one message and returns 1 without an image line. */
static int sweep_run_single(struct muhtari__sweep_run *run, const char *path)
{
    enum muhtari__sweep_class cls = MUHTARI__SWEEP_CLASS_FAIL;
    enum muhtari__sweep_reason reason = MUHTARI__SWEEP_REASON_SETUP_ERROR;
    int reached[MUHTARI__LADDER_RUNG_COUNT] = {0};
    if (sweep_judge(run, path, &cls, &reason, reached) < 0) {
        if (run->share != 0)
            fprintf(stderr, "muhtari-run: cannot open\n");
        else
            fprintf(stderr, "muhtari-run: %s: cannot open\n", path);
        return MUHTARI__EXIT_FAILURE;
    }
    sweep_record(run, cls, reason, reached);
    if (run->share == 0)
        sweep_print_image(run, cls, reason, reached, path);
    sweep_print_summary(run);
    return sweep_status(&run->counts);
}

/* Walks the root, sorts the relative paths, and judges each entry in that
   order, stopping orderly between images. */
static int sweep_run_directory(struct muhtari__sweep_run *run, const char *root)
{
    int overflow = 0;
#ifdef _WIN32
    int walked = sweep_walk_windows(run, root, "", 1, &overflow);
#else
    int walked = sweep_walk_posix(run, root, "", 1, &overflow);
#endif
    if (walked < 0) {
        if (run->share != 0)
            fprintf(stderr, "muhtari-run: cannot open\n");
        else
            fprintf(stderr, "muhtari-run: %s: cannot open\n", root);
        return MUHTARI__EXIT_FAILURE;
    }
    if (overflow != 0) {
        fprintf(stderr, "muhtari-run: sweep: too many entries\n");
        sweep_print_summary(run);
        return MUHTARI__EXIT_FAILURE;
    }
    if (run->entries.count > 1u)
        qsort(run->entries.items, run->entries.count, sizeof(char *), sweep_compare_entry);
    int stopped = 0;
    for (size_t i = 0; i < run->entries.count; i++) {
        if (muhtari__stop_requested() != 0) {
            stopped = 1;
            break;
        }
        const char *relative = run->entries.items[i];
        size_t full_size = 0u, display_size = 0u;
        char *full = sweep_fs_path_join(root, relative, &full_size);
        char *display = run->share == 0 ? sweep_path_join(root, relative, &display_size) : NULL;
        if (full == NULL || (run->share == 0 && display == NULL)) {
            sweep_free(NULL, full, full_size);
            sweep_free(NULL, display, display_size);
            fprintf(stderr, "muhtari-run: out of memory\n");
            sweep_print_summary(run);
            return MUHTARI__EXIT_FAILURE;
        }
        enum muhtari__sweep_class cls;
        enum muhtari__sweep_reason reason;
        int reached[MUHTARI__LADDER_RUNG_COUNT] = {0};
        enum sweep_entry_kind kind = sweep_classify(full, relative);
        if (kind == SWEEP_ENTRY_REGULAR) {
            if (sweep_judge(run, full, &cls, &reason, reached) < 0) {
                cls = MUHTARI__SWEEP_CLASS_FAIL;
                reason = MUHTARI__SWEEP_REASON_UNREADABLE;
            }
        } else {
            cls = MUHTARI__SWEEP_CLASS_SKIPPED;
            switch (kind) {
            case SWEEP_ENTRY_LINK:
                reason = MUHTARI__SWEEP_REASON_LINK;
                break;
            case SWEEP_ENTRY_NOT_FILE:
                reason = MUHTARI__SWEEP_REASON_NOT_A_FILE;
                break;
            case SWEEP_ENTRY_ARCHIVE:
                reason = MUHTARI__SWEEP_REASON_ARCHIVE;
                break;
            default:
                reason = MUHTARI__SWEEP_REASON_UNREADABLE;
                break;
            }
        }
        sweep_record(run, cls, reason, reached);
        if (run->share == 0)
            sweep_print_image(run, cls, reason, reached, display);
        sweep_free(NULL, full, full_size);
        sweep_free(NULL, display, display_size);
    }
    sweep_print_summary(run);
    return stopped != 0 ? MUHTARI__EXIT_DONE : sweep_status(&run->counts);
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
    int status = sweep_path_is_directory(path) ? sweep_run_directory(&run, path)
                                               : sweep_run_single(&run, path);
    /* A broken pipe or a full disk sets the stream's error flag without
       aborting the run, so the status would otherwise report success after
       delivering nothing. */
    if (ferror(out) != 0)
        status = MUHTARI__EXIT_FAILURE;
    sweep_free_run(&run);
    return status;
}
