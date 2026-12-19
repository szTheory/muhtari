/* muhtari-test-predicate, three forms (docs/emulation-tests.md, title, and
   docs/local-sweep.md).

   ROM PREDICATE [--bios FILE] [--pin] [--id ID --result FILE]: evaluates one
   compatibility-ledger predicate on ROM.

     title@F=H  fast boot: frame F's SHA-256 equals H. With --bios: the
                hand-off frame K comes by frame 600, lies in [300, 340],
                and a frame in [K, K + 300) hashes to H.
     boots@F    the weak predicate: from the hand-off (frame 1 on the fast
                boot, K with --bios) to F frames later, DMA ran, at least
                two distinct frames appeared, the CPU is not jammed and at
                least one frame was not a single colour.

   A ";why=<reason>" suffix is the ledger's note and is not evaluated. A
   frame's hash is the SHA-256 of the selected region's native colour bytes,
   320 x 242 for NTSC and 320 x 292 for PAL.
   --pin prints title@F=<hex> for the fast boot's frame F, and fails with
   "single colour" when every byte of that frame is the same, so no blank
   screen is ever pinned. Prints "pass", "fail CODE <detail>" or, when the
   core refuses the image, "refused CODE"; exits 0 on a pass, 1 on a fail, 2
   on a usage error, a file that cannot be read, or a BIOS or instance the
   core cannot use, and 3 on a refusal.

   With --result the library preset's form runs: the fast boot, then, with
   --bios, the BIOS path too, and FILE gets the one line
   "ID,PREDICATE,STATUS,EVIDENCE", STATUS pass only when every path passed,
   EVIDENCE the first 16 hex digits of the fast boot's frame F for a title
   predicate and - otherwise. FILE is removed first, so a run that stops
   early leaves none. It exits 0 once FILE is written, pass or fail, since
   the ratchet judges the line.

   --identify FILE...: prints, for each file, the 40 hex digits of the part-0
   chip SHA-1 of the cartridge-list entry the core's own identification
   matches the file to, or "-" when it matches none or the file cannot be
   read; never a path or a name.

   --ladder FILE: 600 fast-boot frames of a fixed script on port 1 against a
   second instance with no input. Prints "rung NAME" once, when each of
   loads, draws, changes, sound and responds is first reached, then "done";
   "refused CODE" or "fail frame-error <detail>" end it early, with the exit
   statuses above.

   The program includes src/internal.h to read K and the CPU's jam flag and
   MARIA's line statistics. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cartdb.h"
#include "internal.h"
#include "sha256.h"

#define AUDIO_CAPACITY (2u * MUHTARI__MAX_AUDIO_SAMPLES)

/* OpenBIOS shows its Fuji for 320 frames, then hands off at the next
   VBLANK start (tests/boot/test_boot.c gives the window's reasons). A
   title must appear within 300 frames of the hand-off, which must come by
   frame 600. */
#define K_MIN 300u
#define K_MAX 340u
#define K_LIMIT 600u
#define TITLE_WINDOW 300u

/* The ladder's length, and the first frame on which its script presses
   anything. Pause is not scripted: it freezes a title, so every later input
   would read as no response. */
#define LADDER_FRAMES 600u
#define LADDER_FIRST_INPUT 121u

static const struct {
    uint32_t first, last, buttons, switches;
} ladder_script[] = {
    {LADDER_FIRST_INPUT, 130u, 0u, MUHTARI_SWITCH_SELECT},
    {181u, 190u, 0u, MUHTARI_SWITCH_RESET},
    {241u, 250u, MUHTARI_BUTTON_1, 0u},
    {301u, 310u, MUHTARI_BUTTON_2, 0u},
    {361u, 420u, MUHTARI_BUTTON_RIGHT, 0u},
    {421u, 480u, MUHTARI_BUTTON_LEFT, 0u},
    {481u, 540u, MUHTARI_BUTTON_UP, 0u},
    {541u, 600u, MUHTARI_BUTTON_DOWN, 0u},
};

/* The largest F a predicate may name. */
#define F_MAX 100000u

static uint8_t *video;
static int16_t *audio;

/* The bytes of the loaded region's frame, width x height, read after each
   load; hashing and scanning stop there, whatever the buffer holds. */
static size_t frame_bytes;

static void *pred_alloc(void *user, size_t size)
{
    (void)user;
    return malloc(size);
}

static void pred_free(void *user, void *ptr, size_t size)
{
    (void)user;
    (void)size;
    free(ptr);
}

/* Reads at most cap bytes of path into a malloc'd buffer; NULL after a
   message when the file cannot be read, is empty or is longer. */
static uint8_t *read_file(const char *path, size_t cap, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "muhtari-test-predicate: cannot open %s\n", path);
        return NULL;
    }
    uint8_t *buf = (uint8_t *)malloc(cap + 1u);
    size_t got = buf != NULL ? fread(buf, 1u, cap + 1u, f) : 0u;
    int bad = buf == NULL || ferror(f) != 0 || got == 0u || got > cap;
    (void)fclose(f);
    if (bad) {
        fprintf(stderr, "muhtari-test-predicate: cannot read %s\n", path);
        free(buf);
        return NULL;
    }
    *n = got;
    return buf;
}

/* Parses a decimal frame number from 1 to F_MAX at *p, advancing *p; 0
   otherwise. */
static uint32_t parse_frame(const char **p)
{
    uint32_t v = 0u;
    const char *s = *p;
    while (*s >= '0' && *s <= '9' && v <= F_MAX) {
        v = v * 10u + (uint32_t)(*s - '0');
        s++;
    }
    *p = s;
    return v <= F_MAX ? v : 0u;
}

/* A parsed predicate. hash is empty for boots@F and for title@F=-. */
struct predicate {
    int title; /* title@F=H, else boots@F */
    uint32_t f;
    char hash[65];
};

/* Parses text; returns 0 on a malformed predicate. */
static int parse_predicate(const char *text, struct predicate *pr)
{
    memset(pr, 0, sizeof *pr);
    const char *p = text;
    if (strncmp(p, "title@", 6u) == 0) {
        pr->title = 1;
        p += 6;
    } else if (strncmp(p, "boots@", 6u) == 0) {
        p += 6;
    } else {
        return 0;
    }
    pr->f = parse_frame(&p);
    if (pr->f == 0u) {
        return 0;
    }
    if (pr->title) {
        if (*p++ != '=') {
            return 0;
        }
        if (*p == '-') {
            p++;
        } else {
            for (size_t i = 0; i < 64u; i++, p++) {
                if (!((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f'))) {
                    return 0;
                }
                pr->hash[i] = *p;
            }
        }
    }
    return *p == '\0' || strncmp(p, ";why=", 5u) == 0;
}

/* Runs one frame into the given buffers, *samples (when not NULL) getting
   the audio sample count; returns its status. */
static muhtari_status frame_into(muhtari *m, uint8_t *v, int16_t *a, uint32_t *samples)
{
    muhtari_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = v;
    io.video_pitch = MUHTARI__WIDTH;
    io.audio = a;
    io.audio_capacity = AUDIO_CAPACITY;
    muhtari_status st = muhtari_run_frame(m, &io);
    if (samples != NULL) {
        *samples = io.audio_count;
    }
    return st;
}

static muhtari_status frame(muhtari *m)
{
    return frame_into(m, video, audio, NULL);
}

static void print_frame_error(const muhtari *m, muhtari_status st)
{
    printf("fail frame-error frame %llu status %lu\n", (unsigned long long)m->frames + 1u,
           (unsigned long)st);
}

static void frame_hash(char hex[65])
{
    uint8_t d[32];
    muhtari__sha256 s;
    muhtari__sha256_init(&s);
    muhtari__sha256_update(&s, video, frame_bytes);
    muhtari__sha256_final(&s, d);
    muhtari__sha256_hex(d, hex);
}

/* Whether any byte of the frame differs from the first: a non-uniform
   picture, which is the ladder's draws rung. */
static int frame_nonuniform(const uint8_t *v, size_t n)
{
    for (size_t i = 1u; i < n; i++) {
        if (v[i] != v[0]) {
            return 1;
        }
    }
    return 0;
}

/* Whether the last frame's lines ran a DMA burst: a line with DMA off or
   refused keeps zero cost (docs/hardware/maria.md, Statistics). The lines
   scanned are the selected region's, bounded by the statistics array. */
static int dma_ran(const muhtari *m)
{
    uint32_t lines = muhtari__timing(m).lines;
    if (lines > sizeof m->maria.stats / sizeof m->maria.stats[0]) {
        lines = (uint32_t)(sizeof m->maria.stats / sizeof m->maria.stats[0]);
    }
    for (uint32_t line = 0u; line < lines; line++) {
        if (m->maria.stats[line].cost != 0u) {
            return 1;
        }
    }
    return 0;
}

/* Runs to the hand-off: frame 1 on the fast boot, K with a BIOS, which
   must come by K_LIMIT and lie in [K_MIN, K_MAX]. Returns the frames run,
   K, or 0 after printing the failure. */
static uint64_t run_to_handoff(muhtari *m, int bios)
{
    while (muhtari__boot_handoff_frame(m) == 0u && m->frames < K_LIMIT) {
        muhtari_status st = frame(m);
        if (st != MUHTARI_STATUS_OK) {
            print_frame_error(m, st);
            return 0u;
        }
    }
    uint64_t k = muhtari__boot_handoff_frame(m);
    if (k == 0u) {
        printf("fail no-handoff by frame %u\n", K_LIMIT);
        return 0u;
    }
    if (bios && (k < K_MIN || k > K_MAX)) {
        printf("fail handoff-window frame %llu outside [%u, %u]\n", (unsigned long long)k, K_MIN,
               K_MAX);
        return 0u;
    }
    return k;
}

/* Runs frames until the frames run reach last, the hand-off frame's
   window included; at each frame from first on, test(m) decides. Returns
   1 when test passed, 0 after a failure line, -1 when the frames ran
   out. */
static int run_window(muhtari *m, uint64_t first, uint64_t last, int (*test)(muhtari *, int))
{
    if (m->frames >= first && test(m, m->frames == last)) {
        return 1;
    }
    while (m->frames < last) {
        muhtari_status st = frame(m);
        if (st != MUHTARI_STATUS_OK) {
            print_frame_error(m, st);
            return 0;
        }
        if (m->frames >= first && test(m, m->frames == last)) {
            return 1;
        }
    }
    return -1;
}

/* The title test's target and the last frame it hashed, and the boots
   test's running state. */
static const char *want;
static char seen[65];
static char first_hash[65];
static int saw_dma, saw_two, saw_draw;

/* Stops at the window's last frame. */
static int at_last(muhtari *m, int last)
{
    (void)m;
    return last;
}

static int title_test(muhtari *m, int last)
{
    (void)m;
    (void)last;
    frame_hash(seen);
    return strcmp(seen, want) == 0;
}

static int boots_test(muhtari *m, int last)
{
    char hex[65];
    frame_hash(hex);
    if (first_hash[0] == '\0') {
        memcpy(first_hash, hex, sizeof hex);
    } else if (strcmp(hex, first_hash) != 0) {
        saw_two = 1;
    }
    saw_dma |= dma_ran(m);
    saw_draw |= frame_nonuniform(video, frame_bytes);
    return last;
}

static int evaluate(muhtari *m, const struct predicate *pr, int bios, int pin)
{
    uint64_t k = run_to_handoff(m, bios);
    if (k == 0u) {
        return 1;
    }
    if (pin) {
        if (run_window(m, pr->f, pr->f, at_last) == 0) {
            return 1;
        }
        if (frame_nonuniform(video, frame_bytes)) {
            char hex[65];
            frame_hash(hex);
            printf("title@%lu=%s\n", (unsigned long)pr->f, hex);
            return 0;
        }
        printf("fail single colour %02x at frame %lu\n", (unsigned)video[0], (unsigned long)pr->f);
        return 1;
    }
    if (pr->title) {
        if (pr->hash[0] == '\0') {
            printf("fail title-unpinned title@%lu\n", (unsigned long)pr->f);
            return 1;
        }
        want = pr->hash;
        uint64_t first = bios ? k : pr->f;
        uint64_t last = bios ? k + TITLE_WINDOW - 1u : pr->f;
        int r = run_window(m, first, last, title_test);
        if (r == 1) {
            printf("pass frame %llu\n", (unsigned long long)m->frames);
            return 0;
        }
        if (r == -1) {
            printf("fail title-mismatch frames %llu-%llu\n", (unsigned long long)first,
                   (unsigned long long)last);
        }
        return 1;
    }
    first_hash[0] = '\0';
    saw_dma = 0;
    saw_two = 0;
    saw_draw = 0;
    if (run_window(m, k, k + pr->f - 1u, boots_test) == 0) {
        return 1;
    }
    const char *why = !saw_dma        ? "no-dma"
                      : !saw_two      ? "one-frame"
                      : m->cpu.jammed ? "jammed"
                      : !saw_draw     ? "no-draw"
                                      : NULL;
    if (why != NULL) {
        printf("fail %s by frame %llu\n", why, (unsigned long long)m->frames);
        return 1;
    }
    printf("pass\n");
    return 0;
}

/* The code for a refusal of the image itself, or NULL for a fault of the
   arguments, the BIOS or the instance. */
static const char *refusal_code(muhtari_status st)
{
    switch (st) {
    case MUHTARI_STATUS_ERR_INVALID_IMAGE:
        return "invalid-image";
    case MUHTARI_STATUS_ERR_TRUNCATED_IMAGE:
        return "truncated-image";
    case MUHTARI_STATUS_ERR_UNSUPPORTED_SIZE:
        return "unsupported-size";
    case MUHTARI_STATUS_ERR_UNSUPPORTED_2600:
        return "unsupported-2600";
    case MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD:
        return "unsupported-board";
    case MUHTARI_STATUS_ERR_UNSUPPORTED_REGION:
        return "unsupported-region";
    case MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE:
        return "unsupported-device";
    default:
        return NULL;
    }
}

/* Creates an instance in *out and loads rom, with bios when it is not NULL,
   setting frame_bytes. Returns 0, 3 after "refused CODE" when the core
   refuses the image, or 2; the caller destroys *out in every case. */
static int open_instance(const char *name, const uint8_t *rom, size_t rom_n, const uint8_t *bios,
                         size_t bios_n, muhtari **out)
{
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = pred_alloc;
    cfg.allocator.free = pred_free;
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.image = rom;
    media.image_size = rom_n;
    media.bios = bios;
    media.bios_size = bios_n;
    *out = NULL;
    muhtari_status st = muhtari_create(&cfg, out);
    int created = st == MUHTARI_STATUS_OK;
    if (st == MUHTARI_STATUS_OK) {
        st = muhtari_load(*out, &media);
    }
    muhtari_info info;
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    if (st == MUHTARI_STATUS_OK) {
        st = muhtari_get_info(*out, &info);
    }
    if (st == MUHTARI_STATUS_OK) {
        frame_bytes = (size_t)info.width * info.height;
        return 0;
    }
    fprintf(stderr, "muhtari-test-predicate: %s: create or load failed with status %lu\n", name,
            (unsigned long)st);
    const char *code = created ? refusal_code(st) : NULL;
    if (code == NULL) {
        return 2;
    }
    printf("refused %s\n", code);
    return 3;
}

/* Loads rom and evaluates pr; returns evaluate's status, or open_instance's
   when it fails. */
static int run_path(const char *name, const uint8_t *rom, size_t rom_n, const uint8_t *bios,
                    size_t bios_n, const struct predicate *pr, int pin)
{
    muhtari *m = NULL;
    int status = open_instance(name, rom, rom_n, bios, bios_n, &m);
    if (status == 0) {
        status = evaluate(m, pr, bios != NULL, pin);
    }
    muhtari_destroy(m);
    return status;
}

/* The ladder's rungs, in the order docs/local-sweep.md lists them. */
enum { RUNG_LOADS, RUNG_DRAWS, RUNG_CHANGES, RUNG_SOUND, RUNG_RESPONDS, RUNG_COUNT };

/* Prints a rung the first time it is reached, flushed so that a crash or a
   timeout later in the run keeps it. */
static void reach(int *reached, int rung)
{
    static const char *const names[RUNG_COUNT] = {"loads", "draws", "changes", "sound", "responds"};
    if (!reached[rung]) {
        reached[rung] = 1;
        printf("rung %s\n", names[rung]);
        (void)fflush(stdout);
    }
}

/* Sets port 1 and the switches as the script holds them on frame f, or all
   released when scripted is 0. */
static muhtari_status ladder_input(muhtari *m, uint32_t f, int scripted)
{
    muhtari_input in;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    for (size_t i = 0u; scripted && i < sizeof ladder_script / sizeof ladder_script[0]; i++) {
        if (f >= ladder_script[i].first && f <= ladder_script[i].last) {
            in.buttons[0] = ladder_script[i].buttons;
            in.switches = ladder_script[i].switches;
        }
    }
    return muhtari_set_input(m, &in);
}

/* One side of the ladder: an instance and the frame it last produced. */
struct side {
    muhtari *m;
    uint8_t *video;
    int16_t *audio;
    uint32_t samples;
};

/* Runs both sides in lockstep, side 0 scripted and side 1 released, keeping
   frame 1 of side 0 in first. Returns 0 after "done", 1 after a failure
   line, or 2. */
static int climb(struct side side[2], uint8_t *first)
{
    int reached[RUNG_COUNT] = {0};
    int heard = 0;
    int16_t first_sample = 0;
    for (uint32_t f = 1u; f <= LADDER_FRAMES; f++) {
        for (int i = 0; i < 2; i++) {
            if (ladder_input(side[i].m, f, i == 0) != MUHTARI_STATUS_OK) {
                return 2;
            }
            muhtari_status st =
                frame_into(side[i].m, side[i].video, side[i].audio, &side[i].samples);
            if (st != MUHTARI_STATUS_OK) {
                print_frame_error(side[i].m, st);
                return 1;
            }
        }
        reach(reached, RUNG_LOADS);
        const uint8_t *v = side[0].video;
        if (frame_nonuniform(v, frame_bytes)) {
            reach(reached, RUNG_DRAWS);
        }
        if (f == 1u) {
            memcpy(first, v, frame_bytes);
        } else if (memcmp(first, v, frame_bytes) != 0) {
            reach(reached, RUNG_CHANGES);
        }
        for (uint32_t i = 0u; i < side[0].samples; i++) {
            if (!heard) {
                heard = 1;
                first_sample = side[0].audio[i];
            } else if (side[0].audio[i] != first_sample) {
                reach(reached, RUNG_SOUND);
                break;
            }
        }
        if (f >= LADDER_FIRST_INPUT &&
            (side[0].samples != side[1].samples || memcmp(v, side[1].video, frame_bytes) != 0 ||
             memcmp(side[0].audio, side[1].audio, side[0].samples * sizeof *side[0].audio) != 0)) {
            reach(reached, RUNG_RESPONDS);
        }
    }
    printf("done\n");
    return 0;
}

/* The --ladder form. */
static int run_ladder(const char *path)
{
    size_t rom_n = 0u;
    uint8_t *rom = read_file(path, MUHTARI_IMAGE_SIZE_MAX, &rom_n);
    size_t video_size =
        (size_t)MUHTARI__WIDTH * muhtari__timing_for_region(MUHTARI_REGION_PAL).height;
    uint8_t *first = (uint8_t *)malloc(video_size);
    struct side side[2];
    memset(side, 0, sizeof side);
    int status = rom != NULL && first != NULL ? 0 : 2;
    for (int i = 0; i < 2 && status == 0; i++) {
        side[i].video = (uint8_t *)malloc(video_size);
        side[i].audio = (int16_t *)malloc(AUDIO_CAPACITY * sizeof *side[i].audio);
        status = side[i].video != NULL && side[i].audio != NULL
                     ? open_instance(path, rom, rom_n, NULL, 0u, &side[i].m)
                     : 2;
    }
    if (status == 0) {
        status = climb(side, first);
    }
    for (int i = 0; i < 2; i++) {
        muhtari_destroy(side[i].m);
        free(side[i].video);
        free(side[i].audio);
    }
    free(first);
    free(rom);
    return status;
}

/* The --result form: the fast boot, then the BIOS path when bios is not
   NULL, and one line written to path. Returns 0 once the line is written. */
static int run_result(const char *name, const char *text, const uint8_t *rom, size_t rom_n,
                      const uint8_t *bios, size_t bios_n, const struct predicate *pr,
                      const char *id, const char *path)
{
    seen[0] = '\0';
    int fast = run_path(name, rom, rom_n, NULL, 0u, pr, 0);
    char evidence[17] = "-";
    if (pr->title && seen[0] != '\0') {
        memcpy(evidence, seen, 16u);
        evidence[16] = '\0';
    }
    int slow = bios != NULL ? run_path(name, rom, rom_n, bios, bios_n, pr, 0) : 0;
    if (fast == 2 || slow == 2) {
        return 2;
    }
    if (fast == 3 || slow == 3) {
        return 3;
    }
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "muhtari-test-predicate: cannot write %s\n", path);
        return 2;
    }
    int bad = fprintf(f, "%s,%s,%s,%s\n", id, text, fast == 0 && slow == 0 ? "pass" : "fail",
                      evidence) < 0;
    bad |= fclose(f) != 0;
    if (bad) {
        fprintf(stderr, "muhtari-test-predicate: cannot write %s\n", path);
        (void)remove(path);
        return 2;
    }
    return 0;
}

/* Prints the part-0 key of the list entry the core matches the file to. */
static void identify_file(const char *path)
{
    size_t n = 0u;
    uint8_t *img = read_file(path, MUHTARI_IMAGE_SIZE_MAX, &n);
    uint32_t entry = UINT32_MAX;
    if (img != NULL) {
        muhtari_cart_info info;
        (void)muhtari__cart_identify_entry(
            img, n, muhtari__cartdb_7800_keys, muhtari__cartdb_7800_key_count,
            muhtari__cartdb_7800_entries, muhtari__cartdb_7800_entry_count,
            muhtari__cartdb_7800_layouts, muhtari__cartdb_7800_layout_count,
            muhtari__cartdb_2600_prefix, muhtari__cartdb_2600_prefix_count, &info, &entry);
        free(img);
    }
    for (uint32_t k = 0u; entry != UINT32_MAX && k < muhtari__cartdb_7800_key_count; k++) {
        const struct muhtari__cartdb_key *key = &muhtari__cartdb_7800_keys[k];
        if (key->entry == entry && key->part == 0u) {
            for (size_t i = 0u; i < sizeof key->sha1; i++) {
                printf("%02x", (unsigned)key->sha1[i]);
            }
            printf("\n");
            return;
        }
    }
    printf("-\n");
}

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--identify") == 0) {
        for (int i = 2; i < argc; i++) {
            identify_file(argv[i]);
        }
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--identify") == 0) {
        fprintf(stderr, "usage: muhtari-test-predicate --identify FILE...\n");
        return 2;
    }
    if (argc == 3 && strcmp(argv[1], "--ladder") == 0) {
        return run_ladder(argv[2]);
    }
    const char *bios_path = NULL;
    const char *id = NULL;
    const char *result = NULL;
    int pin = 0;
    int usage = argc < 3;
    for (int i = 3; i < argc && !usage; i++) {
        if (strcmp(argv[i], "--pin") == 0) {
            pin = 1;
        } else if (strcmp(argv[i], "--bios") == 0 && i + 1 < argc) {
            bios_path = argv[++i];
        } else if (strcmp(argv[i], "--id") == 0 && i + 1 < argc) {
            id = argv[++i];
        } else if (strcmp(argv[i], "--result") == 0 && i + 1 < argc) {
            result = argv[++i];
        } else {
            usage = 1;
        }
    }
    struct predicate pr;
    if (usage || !parse_predicate(argv[2], &pr) || (pin && (!pr.title || bios_path != NULL)) ||
        (id == NULL) != (result == NULL) || (pin && result != NULL)) {
        fprintf(stderr, "usage: muhtari-test-predicate ROM PREDICATE [--bios FILE] [--pin]\n"
                        "         [--id ID --result FILE]\n"
                        "  PREDICATE: title@F=H, title@F=- with --pin, or boots@F, F >= 1;\n"
                        "  --pin takes no --bios and no --result\n"
                        "       muhtari-test-predicate --identify FILE...\n"
                        "       muhtari-test-predicate --ladder FILE\n");
        return 2;
    }
    if (result != NULL) {
        (void)remove(result);
    }
    size_t rom_n = 0u;
    size_t bios_n = 0u;
    uint8_t *rom = read_file(argv[1], MUHTARI_IMAGE_SIZE_MAX, &rom_n);
    uint8_t *bios =
        bios_path != NULL ? read_file(bios_path, MUHTARI__BIOS_SIZE_MAX, &bios_n) : NULL;
    /* Frame and audio buffers on the heap: wasm32's stack is 64 KiB. The
       video buffer holds the taller (PAL) region's frame. */
    video = (uint8_t *)malloc((size_t)MUHTARI__WIDTH *
                              muhtari__timing_for_region(MUHTARI_REGION_PAL).height);
    audio = (int16_t *)malloc(AUDIO_CAPACITY * sizeof *audio);
    int status = 2;
    if (rom != NULL && (bios_path == NULL || bios != NULL) && video != NULL && audio != NULL) {
        status = result != NULL
                     ? run_result(argv[1], argv[2], rom, rom_n, bios, bios_n, &pr, id, result)
                     : run_path(argv[1], rom, rom_n, bios, bios_n, &pr, pin);
    }
    free(rom);
    free(bios);
    free(video);
    free(audio);
    return status;
}
