/* muhtari-run: the headless runner.
 *
 *   muhtari-run --frames N [--hash-frame N]... [--dump-frame N:FILE]... [[--rom] FILE]
 *   muhtari-run --bench N [--hash-frame N]... [--dump-frame N:FILE]... [[--rom] FILE]
 *   muhtari-run --frames N --boot bios --bios FILE [--hash-frame N]... [--rom] FILE
 *   muhtari-run --probe FILE
 *   muhtari-run --help | --version
 *
 * Runs N frames of one instance, with the cartridge FILE loaded through
 * muhtari_load and fast-booted, or booted through the BIOS with --boot bios
 * --bios FILE, or with no content when there is no FILE; --frames or
 * --bench is required. For each --hash-frame N it prints, after frame N has run:
 *
 *   frame <N> sha256 <64 lowercase hex digits>
 *
 * The hash is SHA-256 over the effective native colour bytes, row-major, top
 * row first. For each --dump-frame N:FILE it writes frame N to FILE as a
 * region-sized RGB PNG in the selected warm palette. --bench N also times each
 * frame and prints the report described in bench.h. With --boot bios it
 * prints the BIOS's SHA-256 to standard error and, after the frames,
 * "handoff_frame K", the frame of the first cartridge opcode fetch.
 * SIGINT or SIGTERM ends the run after the frame in progress; output is
 * flushed. Required save failure returns 1; earlier output failure keeps its status.
 *
 * --probe FILE identifies a cartridge image with muhtari_probe and prints
 * its fields and eight hashes as "key value" lines; it runs no frames.
 * docs/runner.md lists the lines and their formats.
 *
 * Exit statuses are listed in exit_status.h and printed by --help.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <fcntl.h>
#include <wchar.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <limits.h>
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "bench.h"
#include "clock.h"
#include "crc32.h"
#include "exit_status.h"
#include "internal.h"
#include "md5.h"
#include "movie.h"
#include "muhtari.h"
#include "palette.h"
#include "png.h"
#include "sha1.h"
#include "sha256.h"
#include "status_text.h"
#include "stop.h"
#ifdef MUHTARI__LADDER_CONTROL
#include "ladder.h"
#endif

#define WIDTH 320u
#define HEIGHT 242u
#define AUDIO_CAPACITY 801u
#define TRACE_DEFAULT_LIMIT 65536u
#define TRACE_LIMIT_MAX 131072u
#define TRACE_HEADER_MAX 128u
#define TRACE_FOOTER_MAX 64u
#define TRACE_RECORD_FIXED_BYTES 85u
#define TRACE_RECORD_NUMBER_BYTES 64u
#define TRACE_RECORD_MAX_BYTES (TRACE_RECORD_FIXED_BYTES + TRACE_RECORD_NUMBER_BYTES)
#define TRACE_LINE_MAX (TRACE_RECORD_MAX_BYTES + 1u)
#define TRACE_CAPTURE_BYTES_MAX (4u * 1024u * 1024u)
#define TRACE_OUTPUT_BODY_MAX (19u * 1024u * 1024u)
#define TRACE_MAX_PAL_ACCESSES                                                                     \
    ((MUHTARI__TICKS_PER_FRAME_PAL + MUHTARI__SYNTH_OVERSHOOT_TICKS + 3u) / 4u)
_Static_assert(TRACE_MAX_PAL_ACCESSES * 2u <= TRACE_LIMIT_MAX,
               "hard trace cap covers one PAL frame and its CPU overshoot");
_Static_assert(TRACE_LIMIT_MAX * sizeof(struct muhtari__trace_event) <= TRACE_CAPTURE_BYTES_MAX,
               "hard trace cap fits the runner capture memory objective");
_Static_assert(TRACE_LIMIT_MAX *TRACE_RECORD_MAX_BYTES <= TRACE_OUTPUT_BODY_MAX,
               "hard trace cap fits the runner output objective");
_Static_assert(TRACE_RECORD_MAX_BYTES <= TRACE_LINE_MAX,
               "trace line capacity covers every fixed-width numeric field");

#ifdef _WIN32
/* Runner path strings use UTF-8 internally so option parsing stays byte based,
   while every Windows filesystem call crosses into UTF-16 without ACP loss. */
static wchar_t *runner_path_to_wide(const char *path)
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

static FILE *runner_path_open(const char *path, const char *mode)
{
    wchar_t *wide_path = runner_path_to_wide(path);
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

static int runner_path_open_fd(const char *path, int flags, int mode)
{
    wchar_t *wide_path = runner_path_to_wide(path);
    if (wide_path == NULL)
        return -1;
    int fd = _wopen(wide_path, flags, mode);
    int error = errno;
    free(wide_path);
    errno = error;
    return fd;
}

static int runner_path_remove(const char *path)
{
    wchar_t *wide_path = runner_path_to_wide(path);
    if (wide_path == NULL)
        return -1;
    int rc = _wremove(wide_path);
    int error = errno;
    free(wide_path);
    errno = error;
    return rc;
}

static int runner_path_replace(const char *temporary, const char *destination)
{
    wchar_t *wide_temporary = runner_path_to_wide(temporary);
    wchar_t *wide_destination = runner_path_to_wide(destination);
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
static FILE *runner_path_open(const char *path, const char *mode)
{
    return fopen(path, mode);
}

static int runner_path_open_fd(const char *path, int flags, int mode)
{
    return open(path, flags, (mode_t)mode);
}

static int runner_path_remove(const char *path)
{
    return remove(path);
}

static int runner_path_replace(const char *temporary, const char *destination)
{
    return rename(temporary, destination);
}
#endif

typedef struct state_output {
    uint32_t frame;
    const char *path;
} state_output;

/* The allocator the runner hands the core: the C library's malloc and free. */
static void *run_alloc(void *user, size_t size)
{
    (void)user;
    return malloc(size);
}

static void run_free(void *user, void *ptr, size_t size)
{
    (void)user;
    (void)size;
    free(ptr);
}

static const char synopsis[] =
    "usage: muhtari-run --frames N [--hash-frame N]... [--dump-frame N:FILE]... [--rom] FILE\n"
    "       muhtari-run --frames N --trace FILE --trace-frame N --trace-range LO:HI [--trace-limit "
    "N] [--rom] FILE\n"
    "       muhtari-run --frames N [--hash-frame N]... [--dump-frame N:FILE]...\n"
    "       muhtari-run --bench N [--hash-frame N]... [--dump-frame N:FILE]... [[--rom] FILE]\n"
    "       muhtari-run --movie FILE [--frames N | --bench N] [--hash-frame N]...\n"
    "                   [--dump-frame N:FILE]... [[--rom] FILE]\n"
    "       muhtari-run --frames N --boot bios --bios FILE [--hash-frame N]... [--rom] FILE\n"
    "       muhtari-run --probe FILE\n"
    "       muhtari-run --help | --version\n"
    "  --frames N           run N frames (N >= 1)\n"
    "  --bench N            run N frames and report the time per frame\n"
    "  --hash-audio         print whole-run raw transition and mono PCM SHA-256 hashes\n"
    "  --info               print effective region, geometry, rates and palette before frames\n"
    "  --diagnostic         report the fixed 256-byte diagnostic mailbox after --frames\n"
    "  --hash-frame N       print the SHA-256 of frame N (1 <= N <= --frames)\n"
    "  --dump-frame N:FILE  write frame N to FILE as a PNG (1 <= N <= --frames)\n"
    "  --trace FILE         write one selected frame as versioned CPU JSONL\n"
    "  --trace-frame N      select an invocation frame (requires --trace)\n"
    "  --trace-range LO:HI  inclusive instruction-PC / bus-address filter\n"
    "  --trace-limit N      stored matching events (default 65536, max 131072)\n"
    "  [--rom] FILE         load the cartridge image FILE; without it no content runs\n"
    "  --movie FILE         replay a muhtari-movie 1 or 2 FILE, one line per frame;\n"
    "                       --frames defaults to its frame count\n"
    "  --port1 D, --port2 D auto, proline, joystick, none, savekey, atarivox,\n"
    "                      lightgun, paddle, trakball, driving, keypad, st-mouse,\n"
    "                      amiga-mouse, snes2atari or mega7800\n"
    "  Controller models are uncalibrated; see docs/hardware/controllers.md\n"
    "  --region R           the region: auto, ntsc or pal\n"
    "  --boot B             how the cartridge starts: fast (the default) or bios\n"
    "  --bios FILE          the BIOS image --boot bios runs\n"
    "  --save-dir DIR      restore and save raw battery RAM in an existing directory\n"
    "  --save-interval F   dirty save cadence in completed frames (default 60)\n"
    "  --hsc M             high score cartridge: auto, on or off\n"
    "  --expansion E       auto, off, xboard or xm (RAM/POKEY/HSC subset)\n"
    "  --hsc-rom FILE      optional exact 4096-byte HSC firmware\n"
    "  --load-state FILE   restore one compatible canonical machine state\n"
    "  --state-at-frame N:FILE  atomically save the state after N completed frames\n"
    "  --hash-state N      print the canonical state SHA-256 at completed frame N\n"
    "  --frames0           run no frames; use only with content and state options\n"
    "  --probe FILE         print the cartridge image's fields and hashes\n"
    "  --help               print this text and the exit statuses\n"
    "  --version            print the version\n";

static int usage(const char *why)
{
    fprintf(stderr, "muhtari-run: %s\n%s", why, synopsis);
    return MUHTARI__EXIT_USAGE;
}

static void help(void)
{
    fputs(synopsis, stdout);
    fputs("exit status:\n", stdout);
    for (size_t i = 0; i < sizeof muhtari__exit_statuses / sizeof muhtari__exit_statuses[0]; i++) {
        printf(" %2d  %-7s  %s\n", muhtari__exit_statuses[i].code, muhtari__exit_statuses[i].name,
               muhtari__exit_statuses[i].meaning);
    }
}

static void version(void)
{
    muhtari_versions v;
    memset(&v, 0, sizeof v);
    v.size = (uint32_t)sizeof v;
    (void)muhtari_get_versions(&v);
    printf("muhtari-run %lu.%lu.%lu\n", (unsigned long)v.library_major,
           (unsigned long)v.library_minor, (unsigned long)v.library_patch);
}

/* Parses the first len characters of text as a decimal number from 1 to
   4294967295. Returns 0 on any other text. */
static int parse_count(const char *text, size_t len, uint32_t *out)
{
    uint64_t v = 0;
    if (text == NULL || len == 0u) {
        return 0;
    }
    for (const char *p = text; p < text + len; p++) {
        if (*p < '0' || *p > '9') {
            return 0;
        }
        v = v * 10u + (uint64_t)(*p - '0');
        if (v > 0xffffffffu) {
            return 0;
        }
    }
    if (v == 0u) {
        return 0;
    }
    *out = (uint32_t)v;
    return 1;
}

/* Parses a decimal completed-frame point from 0 to 4294967295. */
static int parse_state_point(const char *text, size_t len, uint32_t *out)
{
    uint64_t value = 0u;
    if (text == NULL || len == 0u)
        return 0;
    for (const char *p = text; p < text + len; p++) {
        if (*p < '0' || *p > '9')
            return 0;
        value = value * 10u + (uint64_t)(*p - '0');
        if (value > UINT32_MAX)
            return 0;
    }
    *out = (uint32_t)value;
    return 1;
}

/* SHA-256 of the native colour bytes, which are bytes, so the result does
   not depend on the host's byte order. */
static void hash_frame(const uint8_t *video, const muhtari_info *info, char hex[65])
{
    muhtari__sha256 s;
    uint8_t digest[32];
    muhtari__sha256_init(&s);
    muhtari__sha256_update(&s, video, (size_t)info->width * info->height);
    muhtari__sha256_final(&s, digest);
    muhtari__sha256_hex(digest, hex);
}

typedef int (*sibling_writer)(FILE *stream, void *user);
static int write_sibling_atomic_stream(const char *destination, sibling_writer writer, void *user);

typedef struct png_write_context {
    const uint8_t *video;
    const muhtari_info *info;
    uint8_t *row;
    uint32_t region;
} png_write_context;

/* Serialize one image row at a time into the shared atomic output stream. */
static int dump_frame_stream(FILE *stream, void *user)
{
    const png_write_context *context = (const png_write_context *)user;
    const uint8_t *video = context->video;
    const muhtari_info *info = context->info;
    uint8_t *row = context->row;
    muhtari__png png;
    if (muhtari__png_begin(&png, stream, info->width, info->height) != 0)
        return -1;
    for (uint32_t y = 0u; y < info->height; y++) {
        for (uint32_t x = 0u; x < info->width; x++) {
            uint32_t rgb =
                muhtari__palette_rgb_region(video[(size_t)y * info->width + x], context->region);
            row[3u * x] = (uint8_t)(rgb >> 16);
            row[3u * x + 1u] = (uint8_t)(rgb >> 8);
            row[3u * x + 2u] = (uint8_t)rgb;
        }
        if (muhtari__png_row(&png, row) != 0)
            return -1;
    }
    return muhtari__png_end(&png) == 0 ? 0 : -1;
}

/* Writes the native frame to path as a PNG, converting each byte through the
   warm palette into R, G and B one row at a time. row has room for one row
   of RGB. Returns 0, or 1 after a message when the file cannot be published. */
static int dump_frame(const uint8_t *video, const muhtari_info *info, const char *path,
                      uint8_t *row, uint32_t region)
{
    png_write_context context = {video, info, row, region};
    if (write_sibling_atomic_stream(path, dump_frame_stream, &context) != 0) {
        fprintf(stderr, "muhtari-run: cannot open or write %s\n", path);
        return MUHTARI__EXIT_FAILURE;
    }
    return MUHTARI__EXIT_DONE;
}

/* Writes n bytes as 2n lowercase hex digits and a terminating NUL. */
static void to_hex(const uint8_t *digest, size_t n, char *hex)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        hex[2u * i] = digits[digest[i] >> 4];
        hex[2u * i + 1u] = digits[digest[i] & 0x0fu];
    }
    hex[2u * n] = '\0';
}

/* Prints the SHA-1, SHA-256, MD5 and CRC-32 of n bytes at p, each key
   followed by suffix. */
static void print_hashes(const char *suffix, const uint8_t *p, size_t n)
{
    uint8_t digest[32];
    char hex[65];
    struct muhtari__sha1 sha1;
    muhtari__sha1_init(&sha1);
    muhtari__sha1_update(&sha1, p, n);
    muhtari__sha1_final(&sha1, digest);
    to_hex(digest, 20u, hex);
    printf("sha1%s %s\n", suffix, hex);
    muhtari__sha256 sha256;
    muhtari__sha256_init(&sha256);
    muhtari__sha256_update(&sha256, p, n);
    muhtari__sha256_final(&sha256, digest);
    to_hex(digest, 32u, hex);
    printf("sha256%s %s\n", suffix, hex);
    muhtari__md5 md5;
    muhtari__md5_init(&md5);
    muhtari__md5_update(&md5, p, n);
    muhtari__md5_final(&md5, digest);
    to_hex(digest, 16u, hex);
    printf("md5%s %s\n", suffix, hex);
    printf("crc32%s %08lx\n", suffix, (unsigned long)muhtari__crc32(0u, p, n));
}

/* Prints the eight hash lines: the file as given, then headerless. The
   headerless input follows rcheevos's 7800 rule (rcheevos @1433173220a7,
   src/rhash/hash_rom.c): a file longer than 128 bytes whose bytes 1 to 9
   are "ATARI7800" loses its first 128 bytes; any other file is hashed
   whole. */
static void print_all_hashes(const uint8_t *image, size_t n)
{
    size_t skip = n > 128u && memcmp(image + 1, "ATARI7800", 9u) == 0 ? 128u : 0u;
    print_hashes("", image, n);
    print_hashes("_headerless", image + skip, n - skip);
}

/* Prints key and the names of the bits set in bits, separated by commas, or
   "none". */
static void print_bits(const char *key, muhtari__bit_set set, uint32_t bits)
{
    printf("%s ", key);
    if (bits == 0u) {
        puts("none");
        return;
    }
    const char *separator = "";
    for (uint32_t bit = 0; bit < 32u; bit++) {
        if ((bits >> bit) & 1u) {
            printf("%s%s", separator, muhtari__bit_name(set, bit));
            separator = ",";
        }
    }
    putchar('\n');
}

/* Prints the identity lines of an image probe described, in the order
   docs/runner.md gives: the fields, the raw A78 header fields when the image
   has a header, then one line per warning. */
static void print_identity(const muhtari_cart_info *c)
{
    printf("kind %s\n", muhtari__kind_name(c->kind));
    printf("source %s\n", muhtari__source_name(c->source));
    printf("board %s\n", muhtari__board_name(c->board));
    print_bits("board_options", MUHTARI__BITS_BOARD_OPTIONS, c->board_options);
    printf("rom_size %lu\n", (unsigned long)c->rom_size);
    printf("ram_size %lu\n", (unsigned long)c->ram_size);
    print_bits("sound", MUHTARI__BITS_SOUND, c->sound);
    print_bits("devices", MUHTARI__BITS_DEVICES, c->devices);
    printf("port1 %s\n", muhtari__port_name(c->port1));
    printf("port2 %s\n", muhtari__port_name(c->port2));
    printf("region %s\n", muhtari__region_name(c->region));
    if (c->flags & MUHTARI_CART_HEADER) {
        printf("title %s\n", (const char *)c->title);
        printf("a78_version 0x%02lx\n", (unsigned long)c->a78_version);
        printf("a78_rom_size %lu\n", (unsigned long)c->a78_rom_size);
        printf("a78_cart_type 0x%04lx\n", (unsigned long)c->a78_cart_type);
        printf("a78_port1 0x%02lx\n", (unsigned long)c->a78_port1);
        printf("a78_port2 0x%02lx\n", (unsigned long)c->a78_port2);
        printf("a78_tv 0x%02lx\n", (unsigned long)c->a78_tv);
        printf("a78_save 0x%02lx\n", (unsigned long)c->a78_save);
        printf("a78_xm 0x%02lx\n", (unsigned long)c->a78_xm);
        printf("a78_mapper 0x%02lx\n", (unsigned long)c->a78_mapper);
        printf("a78_mapper_options 0x%02lx\n", (unsigned long)c->a78_mapper_options);
        printf("a78_audio 0x%04lx\n", (unsigned long)c->a78_audio);
        printf("a78_irq 0x%02lx\n", (unsigned long)c->a78_irq);
    }
    if ((c->flags & MUHTARI_CART_ACTIVISION_HALF_SWAPPED) != 0u) {
        printf("flag %s\n", muhtari__bit_name(MUHTARI__BITS_FLAGS, 2u));
    }
    for (uint32_t bit = 0; bit < 32u; bit++) {
        if ((c->warnings >> bit) & 1u) {
            printf("warning %s\n", muhtari__bit_name(MUHTARI__BITS_WARNINGS, bit));
        }
    }
}

/* Reads the file at path into one new buffer of the image cap plus one
   byte, looping on fread until it returns 0. Nothing seeks in the stream or
   asks its position, so a pipe works and no long overflows; a longer file
   stops one byte past the cap, which the core refuses by size. Returns NULL
   after a message when the file cannot be read; the caller frees the
   buffer. */
static uint8_t *read_image(const char *path, size_t *out_n)
{
    const size_t cap = (size_t)MUHTARI_IMAGE_SIZE_MAX + 1u;
    uint8_t *image = (uint8_t *)malloc(cap);
    if (image == NULL) {
        fprintf(stderr, "muhtari-run: out of memory\n");
        return NULL;
    }
    FILE *f = runner_path_open(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "muhtari-run: %s: cannot open\n", path);
        free(image);
        return NULL;
    }
    size_t n = 0;
    for (;;) {
        size_t got = fread(image + n, 1u, cap - n, f);
        if (got == 0u) {
            break;
        }
        n += got;
    }
    int unreadable = ferror(f) != 0;
    (void)fclose(f);
    if (unreadable) {
        fprintf(stderr, "muhtari-run: %s: cannot read\n", path);
        free(image);
        return NULL;
    }
    *out_n = n;
    return image;
}

#ifdef MUHTARI__LADDER_CONTROL
/* The control-only --ladder form: the runner's own sources as a second
   consumer of the shared ladder, built only by the test targets. The
   production binary's source list and definitions never carry
   MUHTARI__LADDER_CONTROL, so --help and the option parser stay unchanged. */

/* Prints a rung the first time it is reached, flushed so a later crash or
   timeout keeps the partial output. */
static void control_rung(void *user, enum muhtari__ladder_rung rung)
{
    (void)user;
    printf("rung %s\n", muhtari__ladder_rung_name(rung));
    (void)fflush(stdout);
}

/* Creates an instance in *out and fast-boots image into it. Returns 0, 2 for
   a setup fault, or 3 after "refused CODE" when the core refuses the image,
   matching the ledger predicate's open_instance. */
static int control_open(const char *path, const uint8_t *image, size_t image_n, muhtari **out)
{
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = run_alloc;
    cfg.allocator.free = run_free;
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.image = image;
    media.image_size = image_n;
    *out = NULL;
    muhtari_status st = muhtari_create(&cfg, out);
    int created = st == MUHTARI_STATUS_OK;
    if (st == MUHTARI_STATUS_OK) {
        st = muhtari_load(*out, &media);
    }
    if (st == MUHTARI_STATUS_OK) {
        return 0;
    }
    const char *code = created ? muhtari__ladder_refusal_name(st) : NULL;
    if (code == NULL) {
        fprintf(stderr, "muhtari-run: %s: create or load failed with status %lu\n", path,
                (unsigned long)st);
        return 2;
    }
    printf("refused %s\n", code);
    return 3;
}

/* Runs the shared ladder over the image at path and prints its lines. Exit
   statuses match the ledger predicate: 0 done, 1 frame-error, 2 setup, usage
   or input-error, 3 refusal. */
static int run_ladder_control(const char *path)
{
    size_t image_n = 0u;
    uint8_t *image = read_image(path, &image_n);
    if (image == NULL) {
        return 2;
    }
    /* The ladder may render a PAL frame; both buffers hold the taller region. */
    size_t video_size =
        (size_t)MUHTARI__WIDTH * muhtari__timing_for_region(MUHTARI_REGION_PAL).height;
    const uint32_t audio_capacity = 2u * MUHTARI__MAX_AUDIO_SAMPLES;
    uint8_t *first = (uint8_t *)malloc(video_size);
    struct muhtari__ladder_side side[2];
    memset(side, 0, sizeof side);
    int status = first != NULL ? 0 : 2;
    for (int i = 0; i < 2 && status == 0; i++) {
        side[i].video = (uint8_t *)malloc(video_size);
        side[i].audio = (int16_t *)malloc((size_t)audio_capacity * sizeof *side[i].audio);
        side[i].audio_capacity = audio_capacity;
        status = side[i].video != NULL && side[i].audio != NULL
                     ? control_open(path, image, image_n, &side[i].m)
                     : 2;
    }
    if (status == 0) {
        muhtari_info info;
        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        if (muhtari_get_info(side[0].m, &info) != MUHTARI_STATUS_OK) {
            status = 2;
        } else {
            size_t frame_bytes = (size_t)info.width * info.height;
            uint64_t frame = 0u;
            muhtari_status frame_status = MUHTARI_STATUS_OK;
            enum muhtari__ladder_stop stop =
                muhtari__ladder_climb(side, first, frame_bytes, control_rung, NULL, &frame,
                                      &frame_status);
            if (stop == MUHTARI__LADDER_STOP_FRAME_ERROR) {
                printf("fail %s frame %llu status %lu\n", muhtari__ladder_stop_name(stop),
                       (unsigned long long)frame, (unsigned long)frame_status);
                status = 1;
            } else if (stop == MUHTARI__LADDER_STOP_INPUT_ERROR) {
                status = 2;
            } else {
                printf("%s\n", muhtari__ladder_stop_name(stop));
            }
        }
    }
    for (int i = 0; i < 2; i++) {
        muhtari_destroy(side[i].m);
        free(side[i].video);
        free(side[i].audio);
    }
    free(first);
    free(image);
    (void)fflush(stdout);
    return status;
}
#endif /* MUHTARI__LADDER_CONTROL */

/* Identifies the image at path and prints what probe found. Returns the
   exit status. */
static int probe(const char *path)
{
    size_t n = 0;
    uint8_t *image = read_image(path, &n);
    if (image == NULL) {
        return MUHTARI__EXIT_FAILURE;
    }

    muhtari_cart_info info;
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    muhtari_status st = muhtari_probe(image, n, &info);
    /* Which lines print follows what probe wrote: everything for OK and an
       unsupported board, the four fields it fills for a 2600 image, only
       the hashes when it wrote nothing, and nothing at all for an image
       too large to read whole. */
    int status = MUHTARI__EXIT_FAILURE;
    if (st == MUHTARI_STATUS_OK || st == MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD) {
        print_identity(&info);
        status = st == MUHTARI_STATUS_OK ? MUHTARI__EXIT_DONE : MUHTARI__EXIT_REFUSED;
    } else if (st == MUHTARI_STATUS_ERR_UNSUPPORTED_2600) {
        printf("kind %s\n", muhtari__kind_name(info.kind));
        printf("source %s\n", muhtari__source_name(info.source));
        printf("rom_size %lu\n", (unsigned long)info.rom_size);
        status = MUHTARI__EXIT_REFUSED;
    }
    if (st != MUHTARI_STATUS_ERR_UNSUPPORTED_SIZE) {
        print_all_hashes(image, n);
    }
    if (st == MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD) {
        fprintf(stderr, "muhtari-run: %s: %s: %s\n", path, muhtari__status_text(st),
                muhtari__board_name(info.board));
    } else if (st != MUHTARI_STATUS_OK) {
        fprintf(stderr, "muhtari-run: %s: %s\n", path, muhtari__status_text(st));
    }
    free(image);
    return status;
}

static int parse_trace_address(const char *text, size_t len, uint16_t *out)
{
    unsigned base = 10u;
    size_t start = 0u;
    uint32_t value = 0u;
    if (text == NULL || len == 0u)
        return 0;
    if (len >= 2u && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        base = 16u;
        start = 2u;
        if (start == len)
            return 0;
    }
    for (size_t i = start; i < len; i++) {
        unsigned digit;
        if (text[i] >= '0' && text[i] <= '9')
            digit = (unsigned)(text[i] - '0');
        else if (base == 16u && text[i] >= 'a' && text[i] <= 'f')
            digit = (unsigned)(text[i] - 'a') + 10u;
        else if (base == 16u && text[i] >= 'A' && text[i] <= 'F')
            digit = (unsigned)(text[i] - 'A') + 10u;
        else
            return 0;
        if (digit >= base || value > (65535u - digit) / base)
            return 0;
        value = value * base + digit;
    }
    *out = (uint16_t)value;
    return 1;
}

static int parse_trace_range(const char *text, size_t len, uint16_t *lo, uint16_t *hi)
{
    if (text == NULL || len == 0u)
        return 0;
    const char *colon = memchr(text, ':', len);
    if (colon == NULL || colon == text || (size_t)(colon - text) + 1u >= len ||
        memchr(colon + 1, ':', len - (size_t)(colon + 1 - text)) != NULL)
        return 0;
    return parse_trace_address(text, (size_t)(colon - text), lo) &&
           parse_trace_address(colon + 1, len - (size_t)(colon + 1 - text), hi);
}

/* The runner's options. Each list has room for one entry per argument. */
typedef struct options {
    uint32_t frames;
    int frames0;
    int bench;
    int hash_audio;
    int info;
    int diagnostic;
    uint32_t *hash_frames;
    uint32_t hash_count;
    uint32_t *dump_frames;
    const char **dump_paths;
    uint32_t dump_count;
    state_output *state_outputs;
    uint32_t state_output_count;
    uint32_t *hash_state_frames;
    uint32_t hash_state_count;
    const char *load_state;
    const char *probe; /* --probe FILE, the whole command line */
    const char *rom;   /* [--rom] FILE, or NULL for no content */
    const char *movie; /* --movie FILE, or NULL */
    uint32_t port[2];  /* --port1, --port2: 0 for auto, else MUHTARI_PORT_* */
    uint32_t region;   /* --region: 0 for auto, else MUHTARI_REGION_* */
    int has_boot;      /* --boot given */
    uint32_t boot;     /* --boot: MUHTARI__MOVIE_BOOT_*, then the boot that runs */
    const char *bios;  /* --bios FILE, or NULL */
    const char *save_dir;
    uint32_t save_interval;
    uint32_t hsc_mode;
    uint32_t expansion;
    int has_expansion;
    int has_hsc;
    const char *hsc_rom;
    const char *trace_file;
    uint32_t trace_frame;
    uint32_t trace_limit;
    uint16_t trace_lo, trace_hi;
    int trace_frame_set;
    int trace_range_set;
    int trace_limit_set;
    int printed; /* --help or --version ran; nothing else to do */
} options;

typedef struct trace_capture {
    struct muhtari__trace_event *events;
    size_t count;
    size_t limit;
    uint16_t lo, hi;
    int truncated;
} trace_capture;

static void trace_capture_event(void *user, const struct muhtari__trace_event *event)
{
    trace_capture *capture = (trace_capture *)user;
    if (capture->truncated)
        return;
    uint16_t address = event->kind == MUHTARI__TRACE_INSTRUCTION ? event->pc : event->addr;
    if (address < capture->lo || address > capture->hi)
        return;
    if (capture->count == capture->limit) {
        capture->truncated = 1;
        return;
    }
    capture->events[capture->count++] = *event;
}

/* The values --port1 and --port2 take, and the movie's port keys. */
static const struct {
    const char *name;
    uint32_t device;
} port_values[] = {
    {"auto", 0u},
    {"proline", MUHTARI_PORT_PROLINE},
    {"joystick", MUHTARI_PORT_JOYSTICK},
    {"none", MUHTARI_PORT_UNPLUGGED},
    {"savekey", MUHTARI_PORT_SAVEKEY},
    {"atarivox", MUHTARI_PORT_ATARIVOX},
    {"lightgun", MUHTARI_PORT_LIGHTGUN},
    {"paddle", MUHTARI_PORT_PADDLE},
    {"trakball", MUHTARI_PORT_TRAKBALL},
    {"driving", MUHTARI_PORT_DRIVING},
    {"keypad", MUHTARI_PORT_KEYPAD},
    {"st-mouse", MUHTARI_PORT_ST_MOUSE},
    {"amiga-mouse", MUHTARI_PORT_AMIGA_MOUSE},
    {"snes2atari", MUHTARI_PORT_SNES2ATARI},
    {"mega7800", MUHTARI_PORT_MEGA7800},
};

static const char *port_name(uint32_t device)
{
    for (size_t i = 0; i < sizeof port_values / sizeof port_values[0]; i++) {
        if (port_values[i].device == device) {
            return port_values[i].name;
        }
    }
    return "?";
}

/* A movie read and checked whole: its header and one input per frame. */
typedef struct replay {
    muhtari__movie_header header;
    muhtari_input *frames;
    uint32_t count;
    uint8_t *bytes;
    size_t bytes_count;
    muhtari__movie_cursor cursor;
} replay;

static int compare_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a;
    uint32_t y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static int same_lexical_path(const char *left, const char *right)
{
    return left != NULL && right != NULL && strcmp(left, right) == 0;
}

/* save_import spells the battery destination from the selected directory and
   cartridge basename. Keep the join byte-exact in UTF-8; separators are ASCII. */
static char *runner_battery_path(const char *directory, const char *image_path)
{
    if (directory == NULL || image_path == NULL)
        return NULL;
    const char *base = image_path;
    for (const char *p = image_path; *p != '\0'; p++) {
        if (*p == '/'
#ifdef _WIN32
            || *p == '\\'
#endif
        )
            base = p + 1;
    }
    const char *dot = strrchr(base, '.');
    size_t stem = dot != NULL && dot != base ? (size_t)(dot - base) : strlen(base);
    size_t directory_len = strlen(directory);
    int needs_separator = directory_len != 0u && directory[directory_len - 1u] != '/' &&
                          directory[directory_len - 1u] != '\\';
    size_t separator_len = (size_t)needs_separator;
    if (stem == 0u || directory_len > SIZE_MAX - separator_len ||
        directory_len + separator_len > SIZE_MAX - stem ||
        directory_len + separator_len + stem > SIZE_MAX - 5u)
        return NULL;
    size_t output_len = directory_len + separator_len + stem + 4u;
    char *output = (char *)malloc(output_len + 1u);
    if (output == NULL)
        return NULL;
    memcpy(output, directory, directory_len);
    if (needs_separator != 0) {
#ifdef _WIN32
        output[directory_len] = '\\';
#else
        output[directory_len] = '/';
#endif
    }
    memcpy(output + directory_len + separator_len, base, stem);
    memcpy(output + directory_len + separator_len + stem, ".sav", 5u);
    return output;
}

/* Normalize a WASI path lexically. Callers must fail closed when collapsing
   `..` would make two distinct spellings appear unrelated. */
#if defined(__wasi__)
static char *runner_normalize_wasi_path(const char *path)
{
    char *cwd = NULL;
    if (path[0] != '/') {
        size_t capacity = 256u;
        for (;;) {
            cwd = (char *)malloc(capacity);
            if (cwd == NULL)
                return NULL;
            if (getcwd(cwd, capacity) != NULL)
                break;
            int error = errno;
            free(cwd);
            cwd = NULL;
            if (error != ERANGE || capacity > SIZE_MAX / 2u)
                return NULL;
            capacity *= 2u;
        }
    }
    size_t path_len = strlen(path);
    size_t cwd_len = cwd != NULL ? strlen(cwd) : 0u;
    if (cwd_len > SIZE_MAX - path_len - 2u) {
        free(cwd);
        return NULL;
    }
    size_t full_capacity = cwd_len + path_len + 2u;
    char *full = (char *)malloc(full_capacity);
    char *normalized = (char *)malloc(full_capacity);
    if (full == NULL || normalized == NULL) {
        free(full);
        free(normalized);
        free(cwd);
        return NULL;
    }
    if (path[0] == '/') {
        memcpy(full, path, path_len + 1u);
    } else {
        (void)snprintf(full, full_capacity, "%s/%s", cwd, path);
    }
    free(cwd);
    size_t out = 1u;
    normalized[0] = '/';
    normalized[1] = '\0';
    const char *cursor = full;
    while (*cursor != '\0') {
        while (*cursor == '/')
            cursor++;
        const char *component = cursor;
        while (*cursor != '\0' && *cursor != '/')
            cursor++;
        size_t component_len = (size_t)(cursor - component);
        if (component_len == 0u || (component_len == 1u && component[0] == '.'))
            continue;
        if (component_len == 2u && component[0] == '.' && component[1] == '.') {
            while (out > 1u && normalized[out - 1u] != '/')
                out--;
            if (out > 1u)
                out--;
            normalized[out] = '\0';
            continue;
        }
        if (out > 1u)
            normalized[out++] = '/';
        memcpy(normalized + out, component, component_len);
        out += component_len;
        normalized[out] = '\0';
    }
    free(full);
    return normalized;
}

static int runner_wasi_has_parent_component(const char *path)
{
    const char *cursor = path;
    while (*cursor != '\0') {
        while (*cursor == '/')
            cursor++;
        const char *component = cursor;
        while (*cursor != '\0' && *cursor != '/')
            cursor++;
        if ((size_t)(cursor - component) == 2u && component[0] == '.' && component[1] == '.')
            return 1;
    }
    return 0;
}
#endif

/* Normalize a target path for comparison. POSIX resolves symlinked parents
   even when the destination is absent; Windows resolves parents through a
   directory handle; WASI uses a rooted lexical spelling. */
#ifdef _WIN32
typedef wchar_t runner_path_char;

static int runner_windows_extended_prefix(const wchar_t *path)
{
    return path[0] == L'\\' && path[1] == L'\\' && path[2] == L'?' && path[3] == L'\\';
}

static wchar_t *runner_wide_duplicate(const wchar_t *text, size_t count)
{
    if (count > SIZE_MAX / sizeof(wchar_t) - 1u)
        return NULL;
    wchar_t *copy = (wchar_t *)malloc((count + 1u) * sizeof *copy);
    if (copy != NULL) {
        memcpy(copy, text, count * sizeof *copy);
        copy[count] = L'\0';
    }
    return copy;
}

static wchar_t *runner_windows_full_path(const wchar_t *path)
{
    if (runner_windows_extended_prefix(path))
        return runner_wide_duplicate(path, wcslen(path));
    DWORD needed = GetFullPathNameW(path, 0u, NULL, NULL);
    if (needed == 0u || needed > 32768u)
        return NULL;
    wchar_t *full = (wchar_t *)malloc((size_t)needed * sizeof *full);
    if (full == NULL)
        return NULL;
    DWORD written = GetFullPathNameW(path, needed, full, NULL);
    if (written == 0u || written >= needed) {
        free(full);
        return NULL;
    }
    return full;
}

static int runner_windows_file_id(const wchar_t *path, FILE_ID_INFO *identity)
{
    HANDLE handle = CreateFileW(path, FILE_READ_ATTRIBUTES,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    int ok =
        GetFileInformationByHandleEx(handle, FileIdInfo, identity, (DWORD)sizeof *identity) != 0;
    DWORD error = ok ? ERROR_SUCCESS : GetLastError();
    (void)CloseHandle(handle);
    if (!ok)
        SetLastError(error);
    return ok;
}

static wchar_t *runner_windows_final_path(const wchar_t *path)
{
    HANDLE handle = CreateFileW(path, FILE_READ_ATTRIBUTES,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (handle == INVALID_HANDLE_VALUE)
        return NULL;
    const DWORD capacity = 32768u;
    wchar_t *resolved = (wchar_t *)malloc((size_t)capacity * sizeof *resolved);
    if (resolved == NULL) {
        (void)CloseHandle(handle);
        return NULL;
    }
    DWORD length = GetFinalPathNameByHandleW(handle, resolved, capacity,
                                             FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    (void)CloseHandle(handle);
    if (length == 0u || length >= capacity) {
        free(resolved);
        return NULL;
    }
    return resolved;
}

static int runner_windows_parent_id(const wchar_t *path, FILE_ID_INFO *identity)
{
    wchar_t *full = runner_windows_full_path(path);
    if (full == NULL)
        return 0;
    wchar_t *last_separator = NULL;
    for (wchar_t *p = full; *p != L'\0'; p++) {
        if (*p == L'/' || *p == L'\\')
            last_separator = p;
    }
    if (last_separator == NULL) {
        free(full);
        return 0;
    }
    size_t parent_len = (size_t)(last_separator - full) + 1u;
    wchar_t *parent = runner_wide_duplicate(full, parent_len);
    free(full);
    if (parent == NULL)
        return 0;
    int ok = runner_windows_file_id(parent, identity);
    free(parent);
    return ok;
}
#else
typedef char runner_path_char;
#endif

static runner_path_char *runner_normalized_target_path(const char *path)
{
#ifdef _WIN32
    wchar_t *wide_path = runner_path_to_wide(path);
    if (wide_path == NULL)
        return NULL;
    int extended = runner_windows_extended_prefix(wide_path);
    wchar_t *full = runner_windows_full_path(wide_path);
    free(wide_path);
    if (full == NULL)
        return NULL;
    wchar_t *base = full;
    wchar_t *last_separator = NULL;
    for (wchar_t *p = full; *p != L'\0'; p++) {
        if (*p == L'/' || *p == L'\\') {
            last_separator = p;
            base = p + 1;
        }
    }
    if (last_separator == NULL) {
        free(full);
        return NULL;
    }
    size_t parent_len = (size_t)(last_separator - full) + 1u;
    wchar_t *parent = runner_wide_duplicate(full, parent_len);
    if (parent == NULL) {
        free(full);
        return NULL;
    }
    wchar_t *canonical_parent = runner_windows_final_path(parent);
    free(parent);
    if (canonical_parent == NULL) {
        free(full);
        return NULL;
    }

    size_t canonical_len = wcslen(canonical_parent);
    size_t parent_wide_len = canonical_len;
    size_t base_wide_len = wcslen(base);
    if (!extended) {
        /* Ordinary Win32 file calls discard trailing ASCII dots and spaces. */
        while (base_wide_len != 0u &&
               (base[base_wide_len - 1u] == L'.' || base[base_wide_len - 1u] == L' '))
            base_wide_len--;
    }
    int separator = parent_wide_len != 0u && canonical_parent[parent_wide_len - 1u] != L'\\' &&
                    canonical_parent[parent_wide_len - 1u] != L'/';
    size_t separator_len = (size_t)separator;
    if (parent_wide_len > SIZE_MAX - separator_len - base_wide_len - 1u ||
        parent_wide_len + separator_len + base_wide_len >= 32768u) {
        free(canonical_parent);
        free(full);
        return NULL;
    }
    size_t normalized_len = parent_wide_len + separator_len + base_wide_len;
    wchar_t *normalized = (wchar_t *)malloc((normalized_len + 1u) * sizeof *normalized);
    if (normalized == NULL) {
        free(canonical_parent);
        free(full);
        return NULL;
    }
    memcpy(normalized, canonical_parent, parent_wide_len * sizeof *normalized);
    if (separator != 0)
        normalized[parent_wide_len] = L'\\';
    memcpy(normalized + parent_wide_len + separator_len, base, base_wide_len * sizeof *normalized);
    normalized[normalized_len] = L'\0';
    free(canonical_parent);
    free(full);
    return normalized;
#elif defined(__wasi__)
    return runner_normalize_wasi_path(path);
#else
    const char *base = path;
    const char *last_separator = NULL;
    for (const char *p = path; *p != '\0'; p++) {
        if (*p == '/') {
            last_separator = p;
            base = p + 1;
        }
    }
    size_t parent_len = last_separator == NULL ? 1u : (size_t)(last_separator - path);
    if (last_separator == path)
        parent_len = 1u;
    if (parent_len == SIZE_MAX)
        return NULL;
    char *parent = (char *)malloc(parent_len + 1u);
    if (parent == NULL)
        return NULL;
    if (last_separator == NULL) {
        parent[0] = '.';
        parent[1] = '\0';
    } else {
        memcpy(parent, path, parent_len);
        parent[parent_len] = '\0';
    }
    char *canonical_parent = realpath(parent, NULL);
    free(parent);
    if (canonical_parent == NULL)
        return NULL;
    size_t parent_n = strlen(canonical_parent);
    size_t base_n = strlen(base);
    int separator = parent_n != 0u && canonical_parent[parent_n - 1u] != '/';
    size_t separator_n = (size_t)separator;
    if (base_n > SIZE_MAX - separator_n - 1u || parent_n > SIZE_MAX - base_n - separator_n - 1u) {
        free(canonical_parent);
        return NULL;
    }
    size_t normalized_n = parent_n + separator_n + base_n;
    char *normalized = (char *)malloc(normalized_n + 1u);
    if (normalized == NULL) {
        free(canonical_parent);
        return NULL;
    }
    memcpy(normalized, canonical_parent, parent_n);
    if (separator)
        normalized[parent_n] = '/';
    memcpy(normalized + parent_n + separator_n, base, base_n);
    normalized[normalized_n] = '\0';
    free(canonical_parent);
    return normalized;
#endif
}

static int runner_paths_equal(const char *left, const char *right)
{
    if (left == NULL || right == NULL)
        return 0;
    if (same_lexical_path(left, right))
        return 1;
#ifdef __wasi__
    /* WASI stat must receive normalized paths; raw dot aliases trap in its resolver. */
    {
        char *normalized_left = runner_normalized_target_path(left);
        char *normalized_right = runner_normalized_target_path(right);
        if (normalized_left == NULL || normalized_right == NULL) {
            free(normalized_left);
            free(normalized_right);
            return -1;
        }
        if (strcmp(normalized_left, normalized_right) == 0) {
            free(normalized_left);
            free(normalized_right);
            return 1;
        }
        if (runner_wasi_has_parent_component(left) || runner_wasi_has_parent_component(right)) {
            free(normalized_left);
            free(normalized_right);
            return -1;
        }
        struct stat left_info, right_info;
        errno = 0;
        int left_exists = stat(normalized_left, &left_info) == 0;
        int left_error = errno;
        errno = 0;
        int right_exists = stat(normalized_right, &right_info) == 0;
        int right_error = errno;
        if ((!left_exists && left_error != ENOENT) || (!right_exists && right_error != ENOENT)) {
            free(normalized_left);
            free(normalized_right);
            return -1;
        }
        if (left_exists && right_exists && left_info.st_ino != 0 &&
            left_info.st_dev == right_info.st_dev && left_info.st_ino == right_info.st_ino) {
            free(normalized_left);
            free(normalized_right);
            return 1;
        }
        free(normalized_left);
        free(normalized_right);
        return 0;
    }
#elif defined(_WIN32)
    wchar_t *wide_left = runner_path_to_wide(left);
    wchar_t *wide_right = runner_path_to_wide(right);
    if (wide_left == NULL || wide_right == NULL) {
        free(wide_left);
        free(wide_right);
        return -1;
    }
    FILE_ID_INFO left_info, right_info;
    int left_exists = runner_windows_file_id(wide_left, &left_info);
    DWORD left_error = left_exists ? ERROR_SUCCESS : GetLastError();
    int right_exists = runner_windows_file_id(wide_right, &right_info);
    DWORD right_error = right_exists ? ERROR_SUCCESS : GetLastError();
    int left_absent =
        !left_exists && (left_error == ERROR_FILE_NOT_FOUND || left_error == ERROR_PATH_NOT_FOUND);
    int right_absent = !right_exists &&
                       (right_error == ERROR_FILE_NOT_FOUND || right_error == ERROR_PATH_NOT_FOUND);
    if ((!left_exists && !left_absent) || (!right_exists && !right_absent)) {
        free(wide_left);
        free(wide_right);
        return -1;
    }
    if (left_exists && right_exists) {
        int equal = left_info.VolumeSerialNumber == right_info.VolumeSerialNumber &&
                    memcmp(left_info.FileId.Identifier, right_info.FileId.Identifier,
                           sizeof left_info.FileId.Identifier) == 0;
        free(wide_left);
        free(wide_right);
        return equal;
    }
    FILE_ID_INFO left_parent, right_parent;
    if (!runner_windows_parent_id(wide_left, &left_parent) ||
        !runner_windows_parent_id(wide_right, &right_parent)) {
        free(wide_left);
        free(wide_right);
        return -1;
    }
    int same_parent = left_parent.VolumeSerialNumber == right_parent.VolumeSerialNumber &&
                      memcmp(left_parent.FileId.Identifier, right_parent.FileId.Identifier,
                             sizeof left_parent.FileId.Identifier) == 0;
    free(wide_left);
    free(wide_right);
    if (!same_parent)
        return 0;
#else
    struct stat left_info, right_info;
    errno = 0;
    int left_exists = stat(left, &left_info) == 0;
    int left_error = errno;
    errno = 0;
    int right_exists = stat(right, &right_info) == 0;
    int right_error = errno;
    if ((!left_exists && left_error != ENOENT) || (!right_exists && right_error != ENOENT))
        return -1;
    if (left_exists && right_exists && left_info.st_ino != 0 &&
        left_info.st_dev == right_info.st_dev && left_info.st_ino == right_info.st_ino)
        return 1;
#endif
    runner_path_char *normalized_left = runner_normalized_target_path(left);
    runner_path_char *normalized_right = runner_normalized_target_path(right);
    if (normalized_left == NULL || normalized_right == NULL) {
        free(normalized_left);
        free(normalized_right);
        return -1;
    }
#ifdef _WIN32
    int comparison = CompareStringOrdinal(normalized_left, -1, normalized_right, -1, TRUE);
    if (comparison == 0) {
        free(normalized_left);
        free(normalized_right);
        return -1;
    }
    int equal = comparison == CSTR_EQUAL;
#else
    int equal = strcmp(normalized_left, normalized_right) == 0;
#endif
    free(normalized_left);
    free(normalized_right);
    return equal;
}

/* Compare all output/input and output/output pairs before a frame can run.
   The battery destination comes from the same helper used by save I/O. */
static int runner_invocation_path_conflicts(const options *o)
{
    const char *inputs[] = {o->rom, o->movie, o->bios, o->hsc_rom, o->load_state};
    char *battery_path = NULL;
    if (o->save_dir != NULL && o->rom != NULL) {
        battery_path = runner_battery_path(o->save_dir, o->rom);
        if (battery_path == NULL)
            return -1;
    }
    size_t output_count = (size_t)o->dump_count + (size_t)o->state_output_count +
                          (o->trace_file != NULL ? 1u : 0u) + (battery_path != NULL ? 1u : 0u);
    if (output_count > SIZE_MAX / sizeof(const char *)) {
        free(battery_path);
        return -1;
    }
    const char **outputs =
        output_count != 0u ? (const char **)malloc(output_count * sizeof *outputs) : NULL;
    if (output_count != 0u && outputs == NULL) {
        free(battery_path);
        return -1;
    }
    size_t out = 0u;
    for (uint32_t i = 0u; i < o->dump_count; i++)
        outputs[out++] = o->dump_paths[i];
    for (uint32_t i = 0u; i < o->state_output_count; i++)
        outputs[out++] = o->state_outputs[i].path;
    if (o->trace_file != NULL)
        outputs[out++] = o->trace_file;
    if (battery_path != NULL)
        outputs[out++] = battery_path;

    int unresolved = 0;
    for (size_t i = 0u; i < output_count; i++) {
        for (size_t j = 0u; j < sizeof inputs / sizeof inputs[0]; j++) {
            int equal = runner_paths_equal(outputs[i], inputs[j]);
            if (equal > 0) {
                free(outputs);
                free(battery_path);
                return 1;
            }
            unresolved |= equal < 0;
        }
        for (size_t j = 0u; j < i; j++) {
            int equal = runner_paths_equal(outputs[i], outputs[j]);
            if (equal > 0) {
                free(outputs);
                free(battery_path);
                return 1;
            }
            unresolved |= equal < 0;
        }
    }
    free(outputs);
    free(battery_path);
    return unresolved ? -1 : 0;
}

/* Returns 0 when the options are spelled right, 2 after a usage message, 1
   when out of memory. check_options checks them against each other once a
   movie, if any, has been read. */
static int parse_options(int argc, char **argv, options *o)
{
    o->hash_frames = (uint32_t *)malloc((size_t)argc * sizeof *o->hash_frames);
    o->dump_frames = (uint32_t *)malloc((size_t)argc * sizeof *o->dump_frames);
    o->dump_paths = (const char **)malloc((size_t)argc * sizeof *o->dump_paths);
    o->state_outputs = (state_output *)malloc((size_t)argc * sizeof *o->state_outputs);
    o->hash_state_frames = (uint32_t *)malloc((size_t)argc * sizeof *o->hash_state_frames);
    if (o->hash_frames == NULL || o->dump_frames == NULL || o->dump_paths == NULL ||
        o->state_outputs == NULL || o->hash_state_frames == NULL) {
        fprintf(stderr, "muhtari-run: out of memory\n");
        return MUHTARI__EXIT_FAILURE;
    }
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        help();
        o->printed = 1;
        return MUHTARI__EXIT_DONE;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        version();
        o->printed = 1;
        return MUHTARI__EXIT_DONE;
    }
    /* --probe takes one file and is the whole command line; a second
       option in the file's place is a usage error. */
    if (argc == 3 && strcmp(argv[1], "--probe") == 0 && strncmp(argv[2], "--", 2u) != 0) {
        o->probe = argv[2];
        return MUHTARI__EXIT_DONE;
    }
    /* Every other option takes one value; an argument that is not an
       option is the cartridge FILE, given at most once. */
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strncmp(arg, "--", 2u) != 0) {
            if (o->rom != NULL) {
                return usage("unexpected argument: give one FILE");
            }
            o->rom = arg;
            continue;
        }
        const char *value = i + 1 < argc ? argv[i + 1] : NULL;
        i++;
        uint32_t n;
        if (strcmp(arg, "--frames") == 0 || strcmp(arg, "--bench") == 0 ||
            strcmp(arg, "--hash-frame") == 0) {
            if (!parse_count(value, value == NULL ? 0u : strlen(value), &n)) {
                return usage("option needs a whole number of 1 or more");
            }
            if (strcmp(arg, "--hash-frame") != 0) {
                if (o->frames != 0u || o->frames0) {
                    return usage("give --frames or --bench once");
                }
                o->frames = n;
                o->bench = strcmp(arg, "--bench") == 0;
            } else {
                o->hash_frames[o->hash_count++] = n;
            }
        } else if (strcmp(arg, "--frames0") == 0) {
            if (o->frames0 || o->frames != 0u || o->bench)
                return usage("--frames0 conflicts with --frames or --bench");
            o->frames0 = 1;
            i--;
        } else if (strcmp(arg, "--hash-state") == 0) {
            if (!parse_state_point(value, value == NULL ? 0u : strlen(value), &n))
                return usage("--hash-state needs a whole number from 0 to 4294967295");
            o->hash_state_frames[o->hash_state_count++] = n;
        } else if (strcmp(arg, "--state-at-frame") == 0) {
            const char *colon = value == NULL ? NULL : strchr(value, ':');
            if (colon == NULL || colon[1] == '\0' || strcmp(colon + 1, "-") == 0 ||
                !parse_state_point(value, colon == NULL ? 0u : (size_t)(colon - value), &n))
                return usage("--state-at-frame needs N:FILE with N from 0 to --frames");
            o->state_outputs[o->state_output_count].frame = n;
            o->state_outputs[o->state_output_count].path = colon + 1;
            o->state_output_count++;
        } else if (strcmp(arg, "--trace") == 0) {
            if (o->trace_file != NULL || value == NULL || value[0] == '\0' ||
                strcmp(value, "-") == 0 || strncmp(value, "--", 2u) == 0)
                return usage("--trace needs one nonempty FILE");
            o->trace_file = value;
        } else if (strcmp(arg, "--trace-frame") == 0) {
            if (o->trace_frame_set ||
                !parse_count(value, value == NULL ? 0u : strlen(value), &o->trace_frame))
                return usage("--trace-frame needs a whole number of 1 or more");
            o->trace_frame_set = 1;
        } else if (strcmp(arg, "--trace-range") == 0) {
            if (o->trace_range_set || !parse_trace_range(value, value == NULL ? 0u : strlen(value),
                                                         &o->trace_lo, &o->trace_hi))
                return usage("--trace-range needs LO:HI from 0 to 65535");
            o->trace_range_set = 1;
        } else if (strcmp(arg, "--trace-limit") == 0) {
            if (o->trace_limit_set ||
                !parse_count(value, value == NULL ? 0u : strlen(value), &o->trace_limit))
                return usage("--trace-limit needs a whole number of 1 or more");
            o->trace_limit_set = 1;
        } else if (strcmp(arg, "--diagnostic") == 0) {
            if (o->diagnostic) {
                return usage("duplicate --diagnostic");
            }
            o->diagnostic = 1;
            i--;
        } else if (strcmp(arg, "--info") == 0) {
            if (o->info)
                return usage("duplicate --info");
            o->info = 1;
            i--;
        } else if (strcmp(arg, "--hash-audio") == 0) {
            if (o->hash_audio)
                return usage("duplicate --hash-audio");
            o->hash_audio = 1;
            i--;
        } else if (strcmp(arg, "--dump-frame") == 0) {
            const char *colon = value == NULL ? NULL : strchr(value, ':');
            if (colon == NULL || colon[1] == '\0' ||
                !parse_count(value, (size_t)(colon - value), &n)) {
                return usage("--dump-frame needs N:FILE with N a whole number of 1 or more");
            }
            o->dump_frames[o->dump_count] = n;
            o->dump_paths[o->dump_count++] = colon + 1;
        } else if (strcmp(arg, "--rom") == 0) {
            if (value == NULL || strncmp(value, "--", 2u) == 0) {
                return usage("--rom needs a FILE");
            }
            if (o->rom != NULL) {
                return usage("unexpected argument: give one FILE");
            }
            o->rom = value;
        } else if (strcmp(arg, "--movie") == 0) {
            if (value == NULL || strncmp(value, "--", 2u) == 0 || o->movie != NULL) {
                return usage("--movie needs one FILE");
            }
            o->movie = value;
        } else if (strcmp(arg, "--load-state") == 0) {
            if (value == NULL || value[0] == '\0' || strcmp(value, "-") == 0 ||
                strncmp(value, "--", 2u) == 0 || o->load_state != NULL)
                return usage("--load-state needs one nonempty FILE");
            o->load_state = value;
        } else if (strcmp(arg, "--port1") == 0 || strcmp(arg, "--port2") == 0) {
            int p = arg[6] - '1';
            size_t v = 0;
            while (v < sizeof port_values / sizeof port_values[0] &&
                   (value == NULL || strcmp(value, port_values[v].name) != 0)) {
                v++;
            }
            if (v == sizeof port_values / sizeof port_values[0]) {
                return usage(
                    p == 0 ? "--port1 needs auto, proline, joystick, none, savekey or atarivox"
                           : "--port2 needs auto, proline, joystick, none, savekey or atarivox");
            }
            o->port[p] = port_values[v].device;
        } else if (strcmp(arg, "--region") == 0) {
            if (value == NULL || (strcmp(value, "auto") != 0 && strcmp(value, "ntsc") != 0 &&
                                  strcmp(value, "pal") != 0)) {
                return usage("--region needs auto, ntsc or pal");
            }
            o->region = strcmp(value, "pal") == 0    ? (uint32_t)MUHTARI_REGION_PAL
                        : strcmp(value, "ntsc") == 0 ? (uint32_t)MUHTARI_REGION_NTSC
                                                     : 0u;
        } else if (strcmp(arg, "--boot") == 0) {
            if (value == NULL || (strcmp(value, "fast") != 0 && strcmp(value, "bios") != 0)) {
                return usage("--boot needs fast or bios");
            }
            o->has_boot = 1;
            o->boot = strcmp(value, "bios") == 0 ? (uint32_t)MUHTARI__MOVIE_BOOT_BIOS
                                                 : (uint32_t)MUHTARI__MOVIE_BOOT_FAST;
        } else if (strcmp(arg, "--bios") == 0) {
            if (value == NULL || strncmp(value, "--", 2u) == 0 || o->bios != NULL) {
                return usage("--bios needs one FILE");
            }
            o->bios = value;
        } else if (strcmp(arg, "--save-interval") == 0) {
            if (o->save_interval != 0u ||
                !parse_count(value, value == NULL ? 0u : strlen(value), &o->save_interval))
                return usage("--save-interval needs one whole number of 1 or more");
        } else if (strcmp(arg, "--save-dir") == 0 || strcmp(arg, "--hsc-rom") == 0) {
            const char **out = strcmp(arg, "--save-dir") == 0 ? &o->save_dir : &o->hsc_rom;
            if (value == NULL || value[0] == '\0' || strncmp(value, "--", 2u) == 0 ||
                *out != NULL) {
                return usage("--save-dir and --hsc-rom each need one path");
            }
            *out = value;
        } else if (strcmp(arg, "--expansion") == 0) {
            if (o->has_expansion || value == NULL ||
                (strcmp(value, "auto") != 0 && strcmp(value, "off") != 0 &&
                 strcmp(value, "xboard") != 0 && strcmp(value, "xm") != 0))
                return usage("--expansion needs auto, off, xboard or xm once");
            o->has_expansion = 1;
            o->expansion = strcmp(value, "off") == 0      ? MUHTARI_EXPANSION_OFF
                           : strcmp(value, "xboard") == 0 ? MUHTARI_EXPANSION_XBOARD
                           : strcmp(value, "xm") == 0     ? MUHTARI_EXPANSION_XM
                                                          : MUHTARI_EXPANSION_AUTO;
        } else if (strcmp(arg, "--hsc") == 0) {
            if (o->has_hsc || value == NULL ||
                (strcmp(value, "auto") != 0 && strcmp(value, "on") != 0 &&
                 strcmp(value, "off") != 0)) {
                return usage("--hsc needs auto, on or off once");
            }
            o->has_hsc = 1;
            o->hsc_mode = strcmp(value, "on") == 0    ? MUHTARI_HSC_ON
                          : strcmp(value, "off") == 0 ? MUHTARI_HSC_OFF
                                                      : MUHTARI_HSC_AUTO;
        } else if (strcmp(arg, "--probe") == 0) {
            return usage("--probe takes one file and no other option");
        } else if (strcmp(arg, "--help") == 0 || strcmp(arg, "--version") == 0) {
            return usage("--help and --version take no other arguments");
        } else {
            return usage("unknown option");
        }
    }
    return MUHTARI__EXIT_DONE;
}

#ifdef _WIN32
static int runner_windows_path_supported(const char *path)
{
    if (path == NULL)
        return 1;
    wchar_t *wide = runner_path_to_wide(path);
    if (wide == NULL)
        return errno == ENOMEM ? -1 : 0;
    int supported = 1;
    if (runner_windows_extended_prefix(wide)) {
        size_t length = wcslen(wide);
        int drive =
            length >= 7u &&
            ((wide[4] >= L'A' && wide[4] <= L'Z') || (wide[4] >= L'a' && wide[4] <= L'z')) &&
            wide[5] == L':' && wide[6] == L'\\';
        int unc = _wcsnicmp(wide, L"\\\\?\\UNC\\", 8u) == 0;
        if (drive) {
            for (size_t i = 0u; i < length; i++) {
                if (wide[i] == L'/')
                    supported = 0;
            }
        } else if (unc) {
            const wchar_t *server = wide + 8u;
            const wchar_t *server_end = wcschr(server, L'\\');
            const wchar_t *share = server_end != NULL ? server_end + 1u : NULL;
            const wchar_t *share_end = share != NULL ? wcschr(share, L'\\') : NULL;
            supported = server_end != NULL && server_end != server && share != NULL &&
                        share[0] != L'\0' && (share_end == NULL || share_end != share);
            for (size_t i = 0u; i < length; i++) {
                if (wide[i] == L'/')
                    supported = 0;
            }
        } else {
            supported = 0;
        }
    } else if ((wide[0] == L'\\' && wide[1] == L'\\' && (wide[2] == L'?' || wide[2] == L'.')) ||
               (wide[0] == L'\\' && wide[1] == L'?' && wide[2] == L'?' && wide[3] == L'\\')) {
        supported = 0;
    }
    free(wide);
    return supported;
}
#endif

static int runner_path_arguments_supported(const options *opt)
{
#ifdef _WIN32
    const char *paths[] = {opt->probe,   opt->rom,        opt->movie,    opt->bios,
                           opt->hsc_rom, opt->load_state, opt->save_dir, opt->trace_file};
    for (size_t i = 0u; i < sizeof paths / sizeof paths[0]; i++) {
        int supported = runner_windows_path_supported(paths[i]);
        if (supported != 1)
            return supported;
    }
    for (uint32_t i = 0u; i < opt->dump_count; i++) {
        int supported = runner_windows_path_supported(opt->dump_paths[i]);
        if (supported != 1)
            return supported;
    }
    for (uint32_t i = 0u; i < opt->state_output_count; i++) {
        int supported = runner_windows_path_supported(opt->state_outputs[i].path);
        if (supported != 1)
            return supported;
    }
#else
    (void)opt;
#endif
    return 1;
}

/* Checks the options against each other and against the movie header h,
   if any: the header wins, so an option that names another device or
   region is a usage error, and --frames defaults to the movie's frame
   count. Returns 0, or 2 after a usage message. The hash frames come back
   sorted with duplicates removed. */
static int check_options(options *o, const muhtari__movie_header *h, uint32_t movie_frames)
{
    char why[128];
    int state_operation =
        o->load_state != NULL || o->state_output_count != 0u || o->hash_state_count != 0u;
    if (state_operation && o->rom == NULL)
        return usage("state options need a cartridge FILE");
    if (state_operation && o->bench)
        return usage("state options cannot be combined with --bench");
    if (o->frames0 &&
        (o->rom == NULL || !state_operation || h != NULL || o->info || o->diagnostic ||
         o->hash_audio || o->hash_count != 0u || o->dump_count != 0u))
        return usage("--frames0 needs content and state options without frame or movie output");
    if (o->save_interval != 0u && o->save_dir == NULL)
        return usage("--save-interval needs --save-dir");
    if (o->save_interval == 0u)
        o->save_interval = 60u;
    if ((o->save_dir != NULL || o->hsc_rom != NULL || o->has_hsc || o->has_expansion) &&
        o->rom == NULL) {
        return usage("save and HSC options need a cartridge FILE");
    }
    if (o->diagnostic && (o->rom == NULL || o->frames == 0u || o->bench)) {
        return usage("--diagnostic needs content and explicit --frames N");
    }
    if (o->frames0 && h != NULL)
        return usage("--frames0 cannot be combined with --movie");
    if (h != NULL) {
        for (int p = 0; p < 2; p++) {
            if (o->port[p] != 0u && o->port[p] != h->device[p]) {
                (void)snprintf(why, sizeof why, "--port%d %s conflicts with the movie's port%d %s",
                               p + 1, port_name(o->port[p]), p + 1, port_name(h->device[p]));
                return usage(why);
            }
        }
        if (o->region != 0u && h->has_region && o->region != h->region) {
            return usage("--region conflicts with the movie's region");
        }
        if (h->has_boot) {
            static const char *const boots[] = {"fast", "bios"};
            if (o->has_boot && o->boot != h->boot) {
                (void)snprintf(why, sizeof why, "--boot %s conflicts with the movie's boot %s",
                               boots[o->boot], boots[h->boot]);
                return usage(why);
            }
            if (h->boot == MUHTARI__MOVIE_BOOT_BIOS && o->bios == NULL) {
                return usage("the movie's boot bios needs --bios FILE");
            }
            o->boot = h->boot;
        }
        if (o->frames == 0u) {
            if (movie_frames == 0u) {
                return usage("the movie has no frames: give --frames N");
            }
            o->frames = movie_frames;
        }
    }
    if (o->frames == 0u && !o->frames0) {
        return usage("--frames N, --bench N or --movie FILE is required");
    }
    int trace_options =
        o->trace_file != NULL || o->trace_frame_set || o->trace_range_set || o->trace_limit_set;
    if (trace_options && o->trace_file == NULL)
        return usage("trace selectors need --trace FILE");
    if (o->trace_file != NULL) {
        if (!o->trace_frame_set || !o->trace_range_set)
            return usage("--trace needs explicit --trace-frame and --trace-range selectors");
        if (o->rom == NULL || o->frames0)
            return usage("--trace needs a content run with frames");
        if (o->trace_frame > o->frames)
            return usage("--trace-frame is beyond --frames");
        if (o->trace_lo > o->trace_hi)
            return usage("--trace-range lower address exceeds upper address");
        if (o->trace_limit_set && o->trace_limit > TRACE_LIMIT_MAX)
            return usage("--trace-limit exceeds the hard maximum of 131072");
        if (!o->trace_limit_set)
            o->trace_limit = TRACE_DEFAULT_LIMIT;
        const size_t trace_limit = (size_t)o->trace_limit;
        if (trace_limit > SIZE_MAX / sizeof(struct muhtari__trace_event) ||
            trace_limit > TRACE_CAPTURE_BYTES_MAX / sizeof(struct muhtari__trace_event) ||
            trace_limit > TRACE_OUTPUT_BODY_MAX / TRACE_RECORD_MAX_BYTES)
            return usage("--trace-limit cannot be represented by this platform");
#if !MUHTARI_TRACE_LOOP
        fprintf(stderr, "muhtari-run: trace support unavailable (MUHTARI_TRACE_LOOP=OFF)\n");
        return MUHTARI__EXIT_REFUSED;
#endif
    }
    if (o->boot == MUHTARI__MOVIE_BOOT_BIOS && o->bios == NULL) {
        return usage("--boot bios needs --bios FILE");
    }
    if (o->boot != MUHTARI__MOVIE_BOOT_BIOS && o->bios != NULL) {
        return usage("--bios needs --boot bios");
    }
    if (o->bios != NULL && o->rom == NULL) {
        return usage("--boot bios needs a cartridge FILE");
    }
    for (uint32_t k = 0; k < o->hash_count; k++) {
        if (o->hash_frames[k] > o->frames) {
            return usage("--hash-frame is beyond --frames");
        }
    }
    for (uint32_t k = 0; k < o->dump_count; k++) {
        if (o->dump_frames[k] > o->frames) {
            return usage("--dump-frame is beyond --frames");
        }
    }
    for (uint32_t i = 0; i < o->state_output_count; i++) {
        const state_output *output = &o->state_outputs[i];
        if (output->frame > o->frames)
            return usage("--state-at-frame is beyond --frames");
        for (uint32_t j = 0; j < i; j++) {
            if (output->frame == o->state_outputs[j].frame)
                return usage("duplicate --state-at-frame point");
            if (same_lexical_path(output->path, o->state_outputs[j].path))
                return usage("duplicate state output path");
        }
        for (uint32_t j = 0; j < o->dump_count; j++) {
            if (same_lexical_path(output->path, o->dump_paths[j]))
                return usage("state output path conflicts with --dump-frame");
        }
        if (same_lexical_path(output->path, o->load_state) ||
            same_lexical_path(output->path, o->movie) || same_lexical_path(output->path, o->rom) ||
            same_lexical_path(output->path, o->bios) || same_lexical_path(output->path, o->hsc_rom))
            return usage("state output path conflicts with an input file");
    }
    for (uint32_t i = 0; i < o->hash_state_count; i++) {
        if (o->hash_state_frames[i] > o->frames)
            return usage("--hash-state is beyond --frames");
        for (uint32_t j = 0; j < i; j++) {
            if (o->hash_state_frames[i] == o->hash_state_frames[j])
                return usage("duplicate --hash-state point");
        }
    }
    int path_conflicts = runner_invocation_path_conflicts(o);
    if (path_conflicts < 0) {
        fprintf(stderr, "muhtari-run: cannot safely validate output path identity\n");
        return MUHTARI__EXIT_FAILURE;
    }
    if (path_conflicts != 0)
        return usage("output path conflicts with an input or another output");
    if (o->hash_state_count > 0u)
        qsort(o->hash_state_frames, o->hash_state_count, sizeof o->hash_state_frames[0],
              compare_u32);
    if (o->hash_count > 0u) {
        qsort(o->hash_frames, o->hash_count, sizeof o->hash_frames[0], compare_u32);
        uint32_t kept = 1;
        for (uint32_t k = 1; k < o->hash_count; k++) {
            if (o->hash_frames[k] != o->hash_frames[kept - 1u]) {
                o->hash_frames[kept++] = o->hash_frames[k];
            }
        }
        o->hash_count = kept;
    }
    return MUHTARI__EXIT_DONE;
}

/* Reads the file at path into a new buffer, at most one byte past the
   movie limit, so the reader refuses a longer file by its size without
   this reading it whole. Sequential reads only, as read_image. Returns
   NULL after a message; the caller frees the buffer. */
static uint8_t *read_movie_file(const char *path, size_t *out_n)
{
    const size_t cap = (size_t)MUHTARI__MOVIE_BYTES_MAX + 1u;
    FILE *f = runner_path_open(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "muhtari-run: %s: cannot open\n", path);
        return NULL;
    }
    size_t size = 4096u;
    size_t n = 0;
    uint8_t *bytes = (uint8_t *)malloc(size);
    while (bytes != NULL) {
        size_t got = fread(bytes + n, 1u, size - n, f);
        n += got;
        if (got == 0u || n == cap) {
            break;
        }
        if (n == size) {
            size_t grown = size * 2u < cap ? size * 2u : cap;
            uint8_t *more = (uint8_t *)realloc(bytes, grown);
            if (more == NULL) {
                free(bytes);
                bytes = NULL;
                break;
            }
            bytes = more;
            size = grown;
        }
    }
    int unreadable = ferror(f) != 0;
    (void)fclose(f);
    if (bytes == NULL) {
        fprintf(stderr, "muhtari-run: out of memory\n");
        return NULL;
    }
    if (unreadable) {
        fprintf(stderr, "muhtari-run: %s: cannot read\n", path);
        free(bytes);
        return NULL;
    }
    *out_n = n;
    return bytes;
}

/* Reads and checks the whole movie at path before any frame runs: one
   pass counts the frames, the second fills them. Returns the exit status;
   a malformed movie exits 1 with its line and column. */
static int read_movie(const char *path, replay *mv)
{
    size_t n = 0;
    uint8_t *bytes = read_movie_file(path, &n);
    if (bytes == NULL) {
        return MUHTARI__EXIT_FAILURE;
    }
    muhtari__movie_error err;
    static const char v2[] = "muhtari-movie 2";
    size_t first = sizeof v2 - 1u;
    if (n >= first && memcmp(bytes, v2, first) == 0 &&
        (n == first || bytes[first] == '\n' || bytes[first] == '\r')) {
        if (muhtari__movie_validate_ex(bytes, n, &mv->header, &mv->count, &mv->cursor, &err) == 0) {
            mv->bytes = bytes;
            mv->bytes_count = n;
            return MUHTARI__EXIT_DONE;
        }
        fprintf(stderr, "muhtari-run: %s:%lu:%lu: %s, expected %s\n", path, (unsigned long)err.line,
                (unsigned long)err.column, err.what, err.expected);
        free(bytes);
        return MUHTARI__EXIT_FAILURE;
    }
    int rc = muhtari__movie_parse(bytes, n, &mv->header, NULL, 0u, &mv->count, &err);
    if (rc == 0) {
        /* At most 1,000,000 frames of 24 bytes, so the size fits size_t. */
        mv->frames = (muhtari_input *)malloc(((size_t)mv->count + 1u) * sizeof *mv->frames);
        if (mv->frames == NULL) {
            fprintf(stderr, "muhtari-run: out of memory\n");
            free(bytes);
            return MUHTARI__EXIT_FAILURE;
        }
        rc = muhtari__movie_parse(bytes, n, &mv->header, mv->frames, mv->count, &mv->count, &err);
    }
    free(bytes);
    if (rc != 0) {
        fprintf(stderr, "muhtari-run: %s:%lu:%lu: %s, expected %s\n", path, (unsigned long)err.line,
                (unsigned long)err.column, err.what, err.expected);
        return MUHTARI__EXIT_FAILURE;
    }
    return MUHTARI__EXIT_DONE;
}

/* A syntax-valid movie may omit region. Once load resolves the console,
   check its complete immutable input before save import, output or execution.
   A copied cursor leaves the replay's first row and EOF state untouched. */
static int movie_region(const options *opt, const replay *mv, const muhtari_info *info)
{
    if (mv == NULL || mv->header.version != 2u ||
        (mv->header.device[0] != MUHTARI_PORT_LIGHTGUN &&
         mv->header.device[1] != MUHTARI_PORT_LIGHTGUN))
        return MUHTARI__EXIT_DONE;
    muhtari__movie_cursor cursor = mv->cursor;
    muhtari__movie_error err;
    muhtari_input_ex in;
    for (uint32_t f = 0u; f < mv->count; f++) {
        uint32_t line = cursor.line;
        size_t start = cursor.pos;
        if (muhtari__movie_next_ex(mv->bytes, mv->bytes_count, &mv->header, &cursor, &in, &err) !=
            1) {
            fprintf(stderr, "muhtari-run: validated movie decode failed\n");
            return MUHTARI__EXIT_FAILURE;
        }
        for (unsigned p = 0u; p < 2u; p++) {
            if (in.port[p].device == MUHTARI_PORT_LIGHTGUN && in.port[p].gun_y >= info->height) {
                /* The immutable row already passed syntax validation. Locate
                   this field's first comma to retain exact Y-column errors. */
                size_t at = start + 1u;
                for (unsigned field = 0u; field < p; field++) {
                    while (at < mv->bytes_count && mv->bytes[at] != '|')
                        at++;
                    at++;
                }
                while (at < mv->bytes_count && mv->bytes[at] != ',')
                    at++;
                fprintf(stderr, "muhtari-run: %s:%u:%u: gun row outside effective region\n",
                        opt->movie, line, (unsigned)(at - start + 2u));
                return MUHTARI__EXIT_FAILURE;
            }
        }
    }
    return MUHTARI__EXIT_DONE;
}

/* Reads the BIOS image at path into a new buffer and prints its SHA-256
   to standard error as "bios_sha256 <hex>". When the movie header h names
   a bios-sha256, the file's SHA-256 must match it. Returns NULL after a
   message; the caller frees the buffer. */
static uint8_t *read_bios(const char *path, const char *movie_path, const muhtari__movie_header *h,
                          size_t *out_n)
{
    uint8_t *bios = read_image(path, out_n);
    if (bios == NULL) {
        return NULL;
    }
    muhtari__sha256 s;
    uint8_t digest[32];
    char hex[65];
    muhtari__sha256_init(&s);
    muhtari__sha256_update(&s, bios, *out_n);
    muhtari__sha256_final(&s, digest);
    to_hex(digest, 32u, hex);
    fprintf(stderr, "bios_sha256 %s\n", hex);
    if (h != NULL && h->has_bios_sha256 && memcmp(digest, h->bios_sha256, sizeof digest) != 0) {
        char want[65];
        to_hex(h->bios_sha256, 32u, want);
        fprintf(stderr, "muhtari-run: %s: bios-sha256 %s does not match %s's SHA-256 %s\n",
                movie_path, want, path, hex);
        free(bios);
        return NULL;
    }
    return bios;
}

/* Runner-owned host files; the core only owns the stable raw span. */
typedef struct save_context {
    char *path;
    uint8_t *data;
    size_t bytes;
    uint64_t persisted_generation;
    int armed;
    int failed;
    uint64_t completed_frames;
} save_context;

static int save_directory(const char *path)
{
#ifdef _WIN32
    wchar_t *wide_path = runner_path_to_wide(path);
    if (wide_path == NULL)
        return 0;
    struct _stat64 st;
    int accessible = _wstat64(wide_path, &st) == 0 && (st.st_mode & _S_IFMT) == _S_IFDIR &&
                     _waccess(wide_path, 6) == 0;
    free(wide_path);
    return accessible;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode) && access(path, R_OK | W_OK | X_OK) == 0;
#endif
}

static FILE *save_read_open(const char *path)
{
#ifdef _WIN32
    wchar_t *wide_path = runner_path_to_wide(path);
    if (wide_path == NULL)
        return NULL;
    struct _stat64 st;
    if (_wstat64(wide_path, &st) != 0) {
        free(wide_path);
        return NULL;
    }
    if ((st.st_mode & _S_IFMT) != _S_IFREG) {
        free(wide_path);
        errno = EINVAL;
        return NULL;
    }
    int fd = _wopen(wide_path, _O_RDONLY | _O_BINARY);
    int error = errno;
    free(wide_path);
    errno = error;
    if (fd < 0)
        return NULL;
    FILE *f = _fdopen(fd, "rb");
    if (f == NULL) {
        int fdopen_error = errno;
        (void)_close(fd);
        errno = fdopen_error;
    }
    return f;
#else
    /* Nonblocking open plus descriptor stat refuses FIFOs even after a path race. */
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
        return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        (void)close(fd);
        errno = EINVAL;
        return NULL;
    }
    FILE *f = fdopen(fd, "rb");
    if (f == NULL) {
        int error = errno;
        (void)close(fd);
        errno = error;
    }
    return f;
#endif
}

static int save_import(save_context *save, muhtari *m, const options *opt)
{
    if (opt->save_dir == NULL)
        return 0;
    if (!save_directory(opt->save_dir)) {
        fprintf(stderr, "muhtari-run: save directory is not accessible\n");
        return MUHTARI__EXIT_FAILURE;
    }
    muhtari_battery_info battery = {0};
    battery.size = (uint32_t)sizeof battery;
    if (muhtari_get_battery(m, &battery) != MUHTARI_STATUS_OK)
        return MUHTARI__EXIT_FAILURE;
    if (battery.bytes == 0u)
        return 0;
    save->path = runner_battery_path(opt->save_dir, opt->rom);
    uint8_t *staging = (uint8_t *)malloc(battery.bytes + 1u);
    if (save->path == NULL || staging == NULL) {
        free(staging);
        return MUHTARI__EXIT_FAILURE;
    }
    memset(staging, 0xFF, battery.bytes + 1u);
    errno = 0;
    FILE *f = save_read_open(save->path);
    int status = 0;
    if (f == NULL) {
        if (errno != ENOENT)
            status = MUHTARI__EXIT_FAILURE;
    } else {
        size_t n = 0u;
        while (n < battery.bytes + 1u) {
            size_t got = fread(staging + n, 1u, battery.bytes + 1u - n, f);
            n += got;
            if (got == 0u)
                break;
        }
        int bad = ferror(f) != 0;
        if (fclose(f) != 0)
            bad = 1;
        status = bad ? MUHTARI__EXIT_FAILURE : n > battery.bytes ? MUHTARI__EXIT_SAVE_SIZE : 0;
    }
    if (status == 0) {
        memcpy(battery.data, staging, battery.bytes);
        save->data = battery.data;
        save->bytes = battery.bytes;
        save->persisted_generation = battery.generation;
        save->armed = 1;
    } else {
        fprintf(stderr, "muhtari-run: %s: %s\n", save->path,
                status == MUHTARI__EXIT_SAVE_SIZE ? "save exceeds battery size"
                                                  : "cannot import save");
    }
    free(staging);
    return status;
}

static int save_replace(const char *temporary, const char *destination)
{
#ifdef _WIN32
    return runner_path_replace(temporary, destination);
#else
    return runner_path_replace(temporary, destination);
#endif
}

typedef struct byte_span_writer {
    const void *bytes;
    size_t count;
} byte_span_writer;

static int write_byte_span(FILE *stream, void *user)
{
    const byte_span_writer *span = (const byte_span_writer *)user;
    return fwrite(span->bytes, 1u, span->count, stream) == span->count ? 0 : -1;
}

/* Writes an owned stream through an exclusive sibling temporary. The destination
   changes only after write, flush, sync and close succeed. */
static int write_sibling_atomic_stream(const char *destination, sibling_writer writer, void *user)
{
    size_t len = strlen(destination);
    char *temporary = len <= SIZE_MAX - 48u ? (char *)malloc(len + 48u) : NULL;
    FILE *f = NULL;
    int owned = 0;
    for (unsigned attempt = 0; temporary != NULL && attempt < 32u; attempt++) {
#ifdef _WIN32
        unsigned long pid = (unsigned long)GetCurrentProcessId();
#elif defined(__wasi__)
        /* WASI has no process IDs; exclusive creation still owns each candidate. */
        unsigned long pid = 0;
#else
        unsigned long pid = (unsigned long)getpid();
#endif
        (void)snprintf(temporary, len + 48u, "%s.tmp.%lu.%u", destination, pid, attempt);
#ifdef _WIN32
        int fd = runner_path_open_fd(temporary, _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY,
                                     _S_IREAD | _S_IWRITE);
#else
        int fd = runner_path_open_fd(temporary, O_CREAT | O_EXCL | O_WRONLY, 0600);
#endif
        if (fd < 0) {
            if (errno == EEXIST)
                continue;
            break;
        }
        owned = 1;
#ifdef _WIN32
        f = _fdopen(fd, "wb");
        if (f == NULL)
            (void)_close(fd);
#else
        f = fdopen(fd, "wb");
        if (f == NULL)
            (void)close(fd);
#endif
        break;
    }
    int bad = f == NULL;
    if (f != NULL) {
        if (writer(f, user) != 0 || fflush(f) != 0)
            bad = 1;
        if (!bad) {
#ifdef _WIN32
            bad = _commit(_fileno(f)) != 0;
#else
            bad = fsync(fileno(f)) != 0;
#endif
        }
        if (fclose(f) != 0)
            bad = 1;
    }
    if (!bad && save_replace(temporary, destination) != 0)
        bad = 1;
    if (owned && bad)
        (void)runner_path_remove(temporary);
    free(temporary);
    return bad ? -1 : 0;
}

/* Writes a complete in-memory artifact with the same ownership and replacement rules. */
static int write_sibling_atomic(const char *destination, const void *bytes, size_t count)
{
    byte_span_writer span = {bytes, count};
    return write_sibling_atomic_stream(destination, write_byte_span, &span);
}

static int trace_format_line(char *line, size_t capacity, const struct muhtari__trace_event *event)
{
    int length =
        snprintf(line, capacity,
                 "{\"kind\":%u,\"tick\":%" PRIu64 ",\"line\":%u,"
                 "\"t\":%u,\"pc\":%u,\"a\":%u,\"x\":%u,\"y\":%u,"
                 "\"s\":%u,\"p\":%u,\"addr\":%u,\"rw\":%u,"
                 "\"value\":%u}\n",
                 (unsigned)event->kind, event->tick, (unsigned)event->line, (unsigned)event->t,
                 (unsigned)event->pc, (unsigned)event->a, (unsigned)event->x, (unsigned)event->y,
                 (unsigned)event->s, (unsigned)event->p, (unsigned)event->addr, (unsigned)event->rw,
                 (unsigned)event->value);
    if (length < 0 || (size_t)length > TRACE_RECORD_MAX_BYTES || (size_t)length >= capacity)
        return -1;
    return length;
}

typedef struct trace_write_context {
    const options *opt;
    const trace_capture *capture;
} trace_write_context;

static int trace_write_stream(FILE *stream, void *user)
{
    const trace_write_context *context = (const trace_write_context *)user;
    const options *opt = context->opt;
    const trace_capture *capture = context->capture;
    char header[TRACE_HEADER_MAX];
    int header_length = snprintf(header, sizeof header,
                                 "{\"format\":\"muhtari-trace\",\"version\":1,\"frame\":%u,"
                                 "\"lo\":%u,\"hi\":%u,\"limit\":%u}\n",
                                 (unsigned)opt->trace_frame, (unsigned)capture->lo,
                                 (unsigned)capture->hi, (unsigned)capture->limit);
    if (header_length < 0 || (size_t)header_length >= sizeof header ||
        fwrite(header, 1u, (size_t)header_length, stream) != (size_t)header_length)
        return -1;
    for (size_t i = 0; i < capture->count; i++) {
        const struct muhtari__trace_event *event = &capture->events[i];
        char line[TRACE_LINE_MAX];
        int length = trace_format_line(line, sizeof line, event);
        if (length < 0 || fwrite(line, 1u, (size_t)length, stream) != (size_t)length)
            return -1;
    }
    char footer[TRACE_FOOTER_MAX];
    int footer_length = snprintf(footer, sizeof footer, "{\"status\":\"%s\",\"count\":%zu}\n",
                                 capture->truncated ? "truncated" : "complete", capture->count);
    if (footer_length < 0 || (size_t)footer_length >= sizeof footer ||
        fwrite(footer, 1u, (size_t)footer_length, stream) != (size_t)footer_length)
        return -1;
    return 0;
}

static int trace_write_file(const options *opt, const trace_capture *capture)
{
    trace_write_context context = {opt, capture};
    return write_sibling_atomic_stream(opt->trace_file, trace_write_stream, &context);
}

static int save_flush(save_context *save, muhtari *m)
{
    if (!save->armed || save->failed)
        return save->failed ? MUHTARI__EXIT_FAILURE : 0;
    muhtari_battery_info battery = {0};
    battery.size = (uint32_t)sizeof battery;
    if (muhtari_get_battery(m, &battery) != MUHTARI_STATUS_OK) {
        save->failed = 1;
        return MUHTARI__EXIT_FAILURE;
    }
    if (battery.generation == save->persisted_generation)
        return 0;
    if (write_sibling_atomic(save->path, save->data, save->bytes) != 0) {
        save->failed = 1;
        fprintf(stderr, "muhtari-run: %s: cannot commit save\n", save->path);
        return MUHTARI__EXIT_FAILURE;
    }
    save->persisted_generation = battery.generation;
    return 0;
}

/* Reads no more than the installed canonical size plus one trailing byte.
   The caller checks the complete read and close before asking the core to load. */
static int read_state_file(const char *path, uint8_t *buffer, size_t bytes)
{
    FILE *f = save_read_open(path);
    if (f == NULL) {
        fprintf(stderr, "muhtari-run: %s: cannot read state file\n", path);
        return MUHTARI__EXIT_FAILURE;
    }
    size_t used = 0u;
    while (used < bytes) {
        size_t got = fread(buffer + used, 1u, bytes - used, f);
        used += got;
        if (got == 0u)
            break;
    }
    uint8_t extra = 0u;
    size_t trailing = used == bytes ? fread(&extra, 1u, 1u, f) : 0u;
    int io_failed = ferror(f) != 0;
    if (fclose(f) != 0)
        io_failed = 1;
    if (io_failed) {
        fprintf(stderr, "muhtari-run: %s: cannot read state file\n", path);
        return MUHTARI__EXIT_FAILURE;
    }
    if (used != bytes || trailing != 0u) {
        fprintf(stderr, "muhtari-run: %s: state file length does not match installed machine\n",
                path);
        return MUHTARI__EXIT_FAILURE;
    }
    return MUHTARI__EXIT_DONE;
}

static int state_capture(const options *opt, muhtari *m, uint8_t *buffer, size_t bytes,
                         uint32_t point)
{
    int save_point = 0;
    int hash_point = 0;
    for (uint32_t i = 0; i < opt->state_output_count; i++)
        save_point |= opt->state_outputs[i].frame == point;
    for (uint32_t i = 0; i < opt->hash_state_count; i++)
        hash_point |= opt->hash_state_frames[i] == point;
    if (!save_point && !hash_point)
        return MUHTARI__EXIT_DONE;

    muhtari_status st = muhtari_save_state(m, buffer, bytes);
    if (st != MUHTARI_STATUS_OK) {
        fprintf(stderr, "muhtari-run: cannot capture state: %s\n", muhtari__status_text(st));
        return MUHTARI__EXIT_FAILURE;
    }
    for (uint32_t i = 0; i < opt->state_output_count; i++) {
        if (opt->state_outputs[i].frame == point &&
            write_sibling_atomic(opt->state_outputs[i].path, buffer, bytes) != 0) {
            fprintf(stderr, "muhtari-run: %s: cannot commit state file\n",
                    opt->state_outputs[i].path);
            return MUHTARI__EXIT_FAILURE;
        }
    }
    for (uint32_t i = 0; i < opt->hash_state_count; i++) {
        if (opt->hash_state_frames[i] == point) {
            uint8_t digest[32];
            char hex[65];
            muhtari__sha256 hash;
            muhtari__sha256_init(&hash);
            muhtari__sha256_update(&hash, buffer, bytes);
            muhtari__sha256_final(&hash, digest);
            to_hex(digest, sizeof digest, hex);
            if (printf("state %lu sha256 %s\n", (unsigned long)point, hex) < 0)
                return MUHTARI__EXIT_FAILURE;
        }
    }
    return MUHTARI__EXIT_DONE;
}

/* Loads the cartridge image at path into m, in region (0 for the
   cartridge's), fast-booted, or booted through the BIOS image at
   bios_path when that is not NULL. When the movie header h names a
   rom-sha256, the image's headerless SHA-256, the --probe
   sha256_headerless, must match it. A refusal by kind, board or region
   exits 77, a mismatch, a malformed image, an invalid BIOS or any other
   failure 1. Returns the exit status. */
static const char *expansion_name(uint32_t kind)
{
    return kind == MUHTARI_EXPANSION_XM       ? "xm"
           : kind == MUHTARI_EXPANSION_XBOARD ? "xboard"
           : kind == MUHTARI_EXPANSION_OFF    ? "off"
                                              : "auto";
}

static int load(muhtari *m, const char *path, uint32_t region, const char *movie_path,
                const muhtari__movie_header *h, const char *bios_path, const options *opt)
{
    size_t n = 0;
    uint8_t *image = read_image(path, &n);
    if (image == NULL) {
        return MUHTARI__EXIT_FAILURE;
    }
    if (h != NULL && h->has_rom_sha256) {
        size_t skip = n > 128u && memcmp(image + 1, "ATARI7800", 9u) == 0 ? 128u : 0u;
        muhtari__sha256 s;
        uint8_t digest[32];
        muhtari__sha256_init(&s);
        muhtari__sha256_update(&s, image + skip, n - skip);
        muhtari__sha256_final(&s, digest);
        if (memcmp(digest, h->rom_sha256, sizeof digest) != 0) {
            char want[65];
            char got[65];
            to_hex(h->rom_sha256, 32u, want);
            to_hex(digest, 32u, got);
            fprintf(stderr,
                    "muhtari-run: %s: rom-sha256 %s does not match %s's headerless SHA-256 %s\n",
                    movie_path, want, path, got);
            free(image);
            return MUHTARI__EXIT_FAILURE;
        }
    }

    size_t bios_n = 0;
    uint8_t *bios = NULL;
    if (bios_path != NULL) {
        bios = read_bios(bios_path, movie_path, h, &bios_n);
        if (bios == NULL) {
            free(image);
            return MUHTARI__EXIT_FAILURE;
        }
    }
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.region = region;
    media.image = image;
    media.image_size = n;
    media.bios = bios;
    media.bios_size = bios_n;
    media.hsc_mode = opt->hsc_mode;
    media.expansion = opt->expansion;
    media.port[0] = h != NULL ? h->device[0] : opt->port[0];
    media.port[1] = h != NULL ? h->device[1] : opt->port[1];
    uint8_t *firmware = NULL;
    muhtari_cart_info cart = {0};
    cart.size = (uint32_t)sizeof cart;
    (void)muhtari_probe(image, n, &cart);
    muhtari_status st = MUHTARI_STATUS_OK;
    /* The core decides the load and the HSC attachment without firmware
       first, so a refused image or a detached HSC never reads the file, and
       an accepted image is loaded again with it. The second load keeps the
       first load's attachment: the core attaches HSC whenever firmware is
       given, and firmware is given only when the first load reported HSC
       attached (src/instance.c battery_prepare). */
    if (opt->hsc_rom != NULL) {
        st = muhtari_load(m, &media);
        if (st == MUHTARI_STATUS_OK) {
            muhtari_battery_info first = {0};
            first.size = (uint32_t)sizeof first;
            if (muhtari_get_battery(m, &first) != MUHTARI_STATUS_OK) {
                free(image);
                free(bios);
                return MUHTARI__EXIT_FAILURE;
            }
            if (!first.hsc_attached) {
                fprintf(stderr, "muhtari-run: HSC firmware requires attached HSC\n");
                free(image);
                free(bios);
                return MUHTARI__EXIT_FAILURE;
            }
            firmware = (uint8_t *)malloc(4097u);
            FILE *f = save_read_open(opt->hsc_rom);
            int bad = firmware == NULL || f == NULL;
            size_t used = 0u;
            if (f != NULL) {
                while (firmware != NULL && used < 4097u) {
                    size_t got = fread(firmware + used, 1u, 4097u - used, f);
                    used += got;
                    if (got == 0u)
                        break;
                }
                if (ferror(f) != 0 || used != 4096u)
                    bad = 1;
                if (fclose(f) != 0)
                    bad = 1;
            }
            if (bad) {
                fprintf(stderr, "muhtari-run: %s: HSC firmware must be a readable 4096-byte file\n",
                        opt->hsc_rom);
                free(firmware);
                free(image);
                free(bios);
                return MUHTARI__EXIT_FAILURE;
            }
            media.hsc_rom = firmware;
            media.hsc_rom_size = used;
        }
    }
    if (st == MUHTARI_STATUS_OK)
        st = muhtari_load(m, &media);
    free(image);
    free(bios);
    free(firmware);
    if (st == MUHTARI_STATUS_OK) {
        muhtari_battery_info b = {0};
        b.size = (uint32_t)sizeof b;
        if (muhtari_get_battery(m, &b) != MUHTARI_STATUS_OK)
            return MUHTARI__EXIT_FAILURE;
        if (b.hsc_attached) {
            if (b.firmware_flags & MUHTARI_HSC_FIRMWARE_STUB) {
                fprintf(
                    stderr,
                    "muhtari-run: HSC stub; no working firmware routines, scores may be wrong\n");
            } else {
                char hex[41];
                to_hex(b.hsc_sha1, 20u, hex);
                fprintf(stderr, "hsc_sha1 %s\n", hex);
                if (b.firmware_flags & MUHTARI_HSC_FIRMWARE_WARN_UNKNOWN)
                    fprintf(stderr, "muhtari-run: unknown HSC firmware identity\n");
                if (b.firmware_flags & MUHTARI_HSC_FIRMWARE_WARN_SIGNATURE)
                    fprintf(stderr, "muhtari-run: HSC firmware lacks C6/FE signatures\n");
            }
        }
        return MUHTARI__EXIT_DONE;
    }
    fprintf(stderr, "muhtari-run: %s: %s%s%s\n",
            st == MUHTARI_STATUS_ERR_INVALID_BIOS ? bios_path : path, muhtari__status_text(st),
            st == MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD ? ": " : "",
            st == MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD ? muhtari__board_name(cart.board) : "");
    if (st == MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE) {
        for (uint32_t bit = 0u; bit < 32u; bit++)
            if ((cart.sound >> bit) & 1u)
                fprintf(stderr, "muhtari-run: unavailable sound configuration: %s\n",
                        muhtari__bit_name(MUHTARI__BITS_SOUND, bit));
    }
    if (st == MUHTARI_STATUS_ERR_UNSUPPORTED_2600 || st == MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD ||
        st == MUHTARI_STATUS_ERR_UNSUPPORTED_REGION ||
        st == MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE) {
        return MUHTARI__EXIT_REFUSED;
    }
    return MUHTARI__EXIT_FAILURE;
}

/* Fills *in with frame f's input and returns 1, or returns 0 when the run
   sets no input. Movie line f is the input set before frame f; the core
   latches it at the VBLANK start that opens the frame (docs/runner.md,
   Movies). Past the movie's end every button is released and the last
   line's difficulty switches are kept. Without a movie, --port1 and
   --port2 set the devices. */
static int frame_input(const options *opt, const replay *mv, uint32_t f, muhtari_input *in)
{
    if (mv != NULL && f <= mv->count) {
        *in = mv->frames[f - 1u];
        return 1;
    }
    memset(in, 0, sizeof *in);
    in->size = (uint32_t)sizeof *in;
    if (mv != NULL) {
        in->device[0] = mv->header.device[0];
        in->device[1] = mv->header.device[1];
        if (mv->count > 0u) {
            in->switches = mv->frames[mv->count - 1u].switches &
                           (MUHTARI_SWITCH_LEFT_DIFFICULTY_A | MUHTARI_SWITCH_RIGHT_DIFFICULTY_A);
        }
        return 1;
    }
    in->device[0] = opt->port[0];
    in->device[1] = opt->port[1];
    return opt->port[0] != 0u || opt->port[1] != 0u;
}

/* Canonical audio evidence: explicit little-endian fields, no host structs. */
static void audio_raw(void *user, uint64_t tick, uint8_t source, uint16_t raw)
{
    uint8_t bytes[11];
    for (unsigned i = 0u; i < 8u; i++)
        bytes[i] = (uint8_t)(tick >> (i * 8u));
    bytes[8] = source;
    bytes[9] = (uint8_t)raw;
    bytes[10] = (uint8_t)(raw >> 8);
    muhtari__sha256_update(user, bytes, sizeof bytes);
}
static void audio_pcm(muhtari__sha256 *hash, const int16_t *samples, uint32_t count)
{
    for (uint32_t i = 0u; i < count; i++) {
        uint16_t bits = (uint16_t)samples[i];
        uint8_t bytes[2] = {(uint8_t)bits, (uint8_t)(bits >> 8)};
        muhtari__sha256_update(hash, bytes, sizeof bytes);
    }
}
static void audio_digest(const char *key, muhtari__sha256 *hash)
{
    uint8_t bytes[32];
    char hex[65];
    muhtari__sha256_final(hash, bytes);
    muhtari__sha256_hex(bytes, hex);
    printf("%s %s\n", key, hex);
}

/* Runs the frames into heap buffers (a 77,440-byte local would overflow a
   64 KiB stack, as wasm32's is). Returns the exit status. */
static int run(const options *opt, replay *mv)
{
    uint8_t *video = NULL;
    int16_t *audio = NULL;
    uint8_t *row = NULL;
    uint8_t *state_buffer = NULL;
    size_t state_bytes = 0u;
    /* One microsecond sample per frame for --bench, on the heap: 300,000
       frames take 1.2 MB. A count whose buffer size does not fit in size_t
       is out of memory, not a wrapped, too-small allocation. */
    size_t sample_bytes = opt->bench ? muhtari__bench_bytes(opt->frames) : 0u;
    uint32_t *samples = sample_bytes != 0u ? (uint32_t *)malloc(sample_bytes) : NULL;
    if (opt->bench && samples == NULL) {
        fprintf(stderr, "muhtari-run: out of memory\n");
        free(video);
        free(audio);
        free(row);
        free(samples);
        return MUHTARI__EXIT_FAILURE;
    }

    trace_capture capture = {0};
    if (opt->trace_file != NULL) {
        capture.limit = (size_t)opt->trace_limit;
        capture.lo = opt->trace_lo;
        capture.hi = opt->trace_hi;
        if (capture.limit > SIZE_MAX / sizeof *capture.events ||
            capture.limit > TRACE_CAPTURE_BYTES_MAX / sizeof *capture.events ||
            capture.limit > TRACE_OUTPUT_BODY_MAX / TRACE_RECORD_MAX_BYTES) {
            fprintf(stderr, "muhtari-run: trace limit cannot be represented\n");
            free(samples);
            return MUHTARI__EXIT_FAILURE;
        }
        capture.events =
            (struct muhtari__trace_event *)malloc(capture.limit * sizeof *capture.events);
        if (capture.events == NULL) {
            fprintf(stderr, "muhtari-run: out of memory for trace capture\n");
            free(capture.events);
            free(samples);
            return MUHTARI__EXIT_FAILURE;
        }
    }

    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = run_alloc;
    cfg.allocator.free = run_free;
    muhtari *m = NULL;
    muhtari_status st = muhtari_create(&cfg, &m);
    if (st != MUHTARI_STATUS_OK) {
        fprintf(stderr, "muhtari-run: muhtari_create failed with status %lu\n", (unsigned long)st);
        free(video);
        free(audio);
        free(row);
        free(samples);
        free(state_buffer);
        free(capture.events);
        return MUHTARI__EXIT_FAILURE;
    }

    const muhtari__movie_header *h = mv != NULL ? &mv->header : NULL;
    uint32_t region = h != NULL && h->has_region ? h->region : opt->region;
    int status = MUHTARI__EXIT_DONE;
    int trace_written = 0;
    save_context save = {0};
    muhtari__sha256 raw_hash, pcm_hash, tentative;
    muhtari__sha256_init(&raw_hash);
    muhtari__sha256_init(&pcm_hash);
    tentative = raw_hash;
    if (status == 0 && opt->hash_audio && muhtari__synth_observe(m, audio_raw, &tentative) != 0) {
        fprintf(stderr, "muhtari-run: audio observation allocation failed\n");
        status = MUHTARI__EXIT_FAILURE;
    }
    if (status == 0 && opt->rom != NULL) {
        status = load(m, opt->rom, region, opt->movie, h, opt->bios, opt);
    } else if (h != NULL && h->has_rom_sha256) {
        fprintf(stderr, "muhtari-run: %s: rom-sha256 names a cartridge, and none was given\n",
                opt->movie);
        status = MUHTARI__EXIT_FAILURE;
    }
    muhtari_info info = {0};
    info.size = (uint32_t)sizeof info;
    if (status == 0 && muhtari_get_info(m, &info) != MUHTARI_STATUS_OK)
        status = MUHTARI__EXIT_FAILURE;
    if (status == 0)
        status = movie_region(opt, mv, &info);
    if (status == 0 && opt->rom != NULL)
        status = save_import(&save, m, opt);
    if (status == 0 &&
        (opt->load_state != NULL || opt->state_output_count != 0u || opt->hash_state_count != 0u)) {
        state_bytes = muhtari_state_size(m);
        state_buffer = state_bytes != 0u ? (uint8_t *)malloc(state_bytes) : NULL;
        if (state_buffer == NULL) {
            fprintf(stderr, "muhtari-run: cannot allocate canonical state buffer\n");
            status = MUHTARI__EXIT_FAILURE;
        } else if (opt->load_state != NULL) {
            status = read_state_file(opt->load_state, state_buffer, state_bytes);
            if (status == 0) {
                st = muhtari_load_state(m, state_buffer, state_bytes);
                if (st != MUHTARI_STATUS_OK) {
                    fprintf(stderr, "muhtari-run: %s: state refused: %s\n", opt->load_state,
                            muhtari__status_text(st));
                    status = MUHTARI__EXIT_FAILURE;
                }
            }
        }
    }
    if (status == 0 && !opt->frames0) {
        size_t width = info.width, height = info.height, capacity = info.max_audio_samples;
        if (height == 0u || width == 0u || width > SIZE_MAX / height || width > SIZE_MAX / 3u ||
            capacity > SIZE_MAX / sizeof *audio) {
            status = MUHTARI__EXIT_FAILURE;
        } else {
            video = (uint8_t *)malloc((size_t)info.width * info.height);
            audio = (int16_t *)malloc((size_t)info.max_audio_samples * sizeof *audio);
            row = (uint8_t *)malloc((size_t)3u * info.width);
            if (video == NULL || audio == NULL || row == NULL) {
                fprintf(stderr, "muhtari-run: out of memory\n");
                status = MUHTARI__EXIT_FAILURE;
            }
        }
    }
    if (status == 0 && opt->info) {
        int pal = m->effective_region == MUHTARI_REGION_PAL;
        if (printf("region %s\nwidth %u\nheight %u\nfps_num %u\nfps_den %u\npar_num %u\n"
                   "par_den %u\npalette %s\n",
                   pal ? "pal" : "ntsc", info.width, info.height, info.fps_num, info.fps_den,
                   info.par_num, info.par_den, pal ? "warm_pal" : "warm_ntsc") < 0)
            status = MUHTARI__EXIT_FAILURE;
        print_bits("requested_devices", MUHTARI__BITS_DEVICES, m->cart.info.devices);
        print_bits("requested_sound", MUHTARI__BITS_SOUND, m->cart.info.sound);
        muhtari_battery_info b = {0};
        b.size = (uint32_t)sizeof b;
        (void)muhtari_get_battery(m, &b);
        if (printf("expansion %s\nhsc_attached %u\n", expansion_name(info.expansion),
                   b.hsc_attached) < 0)
            status = MUHTARI__EXIT_FAILURE;
    }
    uint64_t audio_frames = 0u, audio_samples = 0u;
    uint32_t next_hash = 0;
    uint32_t timed = 0;
    uint64_t total_ns = 0;
    uint32_t save_interval = opt->save_interval != 0u ? opt->save_interval : 60u;
    if (status == 0 && state_buffer != NULL)
        status = state_capture(opt, m, state_buffer, state_bytes, 0u);
    /* A 64-bit count, so the loop ends when --frames is 4294967295. */
    for (uint64_t n = 1;
         status == MUHTARI__EXIT_DONE && n <= opt->frames && !muhtari__stop_requested(); n++) {
        uint32_t f = (uint32_t)n;
        muhtari_frame io;
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = video;
        io.video_pitch = info.width;
        io.audio = audio;
        io.audio_capacity = info.max_audio_samples;
        if (mv != NULL && mv->header.version == 1u) {
            muhtari_input in;
            (void)frame_input(opt, mv, f, &in);
            st = muhtari_set_input(m, &in);
        } else {
            muhtari_input_ex in = {0};
            in.size = (uint32_t)sizeof in;
            if (mv != NULL) {
                muhtari__movie_error err;
                if (muhtari__movie_next_ex(mv->bytes, mv->bytes_count, &mv->header, &mv->cursor,
                                           &in, &err) < 0) {
                    fprintf(stderr, "muhtari-run: validated movie decode failed\n");
                    status = MUHTARI__EXIT_FAILURE;
                    break;
                }
            } else {
                in.port[0].device = opt->port[0];
                in.port[1].device = opt->port[1];
            }
            st = muhtari_set_input_ex(m, &in);
        }
        if (st != MUHTARI_STATUS_OK) {
            fprintf(stderr, mv != NULL && mv->header.version == 1u
                                ? "muhtari-run: muhtari_set_input failed\n"
                                : "muhtari-run: muhtari_set_input_ex failed\n");
            status = MUHTARI__EXIT_FAILURE;
            break;
        }
        uint64_t start_ns = opt->bench ? muhtari__clock_ns() : 0u;
        tentative = raw_hash;
        int capture_frame = opt->trace_file != NULL && f == opt->trace_frame;
        if (capture_frame) {
            m->trace_callback = trace_capture_event;
            m->trace_user = &capture;
        }
        st = muhtari_run_frame(m, &io);
        if (capture_frame) {
            m->trace_callback = NULL;
            m->trace_user = NULL;
        }
        if (opt->bench) {
            uint64_t ns = muhtari__clock_ns() - start_ns;
            samples[timed++] = muhtari__bench_us(ns);
            total_ns += ns;
        }
        if (st == MUHTARI_STATUS_ERR_BIOS_REJECTED_CART) {
            save.armed = 0;
            fprintf(stderr, "muhtari-run: %s: %s\n", opt->rom, muhtari__status_text(st));
            status = MUHTARI__EXIT_REFUSED;
            break;
        }
        if (st != MUHTARI_STATUS_OK) {
            fprintf(stderr, "muhtari-run: muhtari_run_frame failed with status %lu\n",
                    (unsigned long)st);
            status = MUHTARI__EXIT_FAILURE;
            break;
        }
        save.completed_frames++;
        if (capture_frame) {
            if (trace_write_file(opt, &capture) != 0) {
                fprintf(stderr, "muhtari-run: %s: cannot serialize or commit trace file\n",
                        opt->trace_file);
                status = MUHTARI__EXIT_FAILURE;
                break;
            }
            trace_written = 1;
        }
        if (state_buffer != NULL && state_capture(opt, m, state_buffer, state_bytes,
                                                  (uint32_t)save.completed_frames) != 0) {
            status = MUHTARI__EXIT_FAILURE;
            break;
        }
        if (opt->hash_audio) {
            raw_hash = tentative;
            audio_pcm(&pcm_hash, audio, io.audio_count);
            audio_frames++;
            audio_samples += io.audio_count;
        }
        if (next_hash < opt->hash_count && opt->hash_frames[next_hash] == f) {
            next_hash++;
            char hex[65];
            hash_frame(video, &info, hex);
            printf("frame %lu sha256 %s\n", (unsigned long)f, hex);
        }
        for (uint32_t k = 0; k < opt->dump_count && status == 0; k++) {
            if (opt->dump_frames[k] == f) {
                status = dump_frame(video, &info, opt->dump_paths[k], row, m->effective_region);
            }
        }
        /* Consume before I/O so a request arriving during a save remains pending. */
        int requested = muhtari__flush_requested();
        if ((requested || save.completed_frames % save_interval == 0u) &&
            save_flush(&save, m) != 0 && status == 0)
            status = MUHTARI__EXIT_FAILURE;
        /* A stop request ends the run only between whole frames, after the
           frame's outputs are written. */
        if (status != 0 || muhtari__stop_requested()) {
            break;
        }
    }

    if (status == MUHTARI__EXIT_DONE && opt->trace_file != NULL && !trace_written) {
        fprintf(stderr, "muhtari-run: selected trace frame did not complete\n");
        status = MUHTARI__EXIT_FAILURE;
    }

    /* The hand-off frame is read through an internal call, not the public
       API: the public header carries only what an embedder needs, and K is
       a test and diagnostic observable. The runner is built in this tree
       against the static core, and already includes src/ for SHA-1. */
    if (status == MUHTARI__EXIT_DONE && opt->bios != NULL) {
        uint64_t k = muhtari__boot_handoff_frame(m);
        if (k == 0u) {
            puts("handoff_frame none");
        } else {
            printf("handoff_frame %llu\n", (unsigned long long)k);
        }
    }
    if (status == MUHTARI__EXIT_DONE && mv != NULL) {
        muhtari_counters c;
        memset(&c, 0, sizeof c);
        c.size = (uint32_t)sizeof c;
        if (muhtari_get_counters(m, &c) != MUHTARI_STATUS_OK) {
            fprintf(stderr, "muhtari-run: muhtari_get_counters failed\n");
            status = MUHTARI__EXIT_FAILURE;
        } else {
            printf("lag_frames %llu\n", (unsigned long long)c.lag_frames);
        }
    }
    if (status == MUHTARI__EXIT_DONE && opt->bench) {
        char report[512];
        size_t len = muhtari__bench_format(report, sizeof report, samples, timed, total_ns);
        fwrite(report, 1u, len, stdout);
    }

    if (status == 0 && opt->hash_audio) {
        muhtari_versions v = {0};
        v.size = sizeof v;
        (void)muhtari_get_versions(&v);
        audio_digest("audio_transitions_sha256", &raw_hash);
        audio_digest("audio_pcm_sha256", &pcm_hash);
        printf("audio_frames %llu\naudio_samples %llu\naudio_rate "
               "48000/1\naudio_behaviour_revision %u\naudio_synthesis exact-q23-16x64-dc20\n",
               (unsigned long long)audio_frames, (unsigned long long)audio_samples,
               v.behaviour_revision);
    }
    if (status == MUHTARI__EXIT_DONE && opt->diagnostic) {
        muhtari_span span = {0};
        char hex[513];
        span.size = (uint32_t)sizeof span;
        if (muhtari_get_memory(m, MUHTARI_MEMORY_SYSTEM_RAM, &span) != MUHTARI_STATUS_OK ||
            span.data == NULL || span.bytes < 0xB00u) {
            fprintf(stderr, "muhtari-run: cannot read diagnostic mailbox\n");
            status = MUHTARI__EXIT_FAILURE;
        } else {
            to_hex((const uint8_t *)span.data + 0xA00u, 256u, hex);
            if (printf("diagnostic %s\n", hex) < 0) {
                status = MUHTARI__EXIT_FAILURE;
            }
        }
    }
    if ((fflush(stdout) != 0 || ferror(stdout) != 0) && status == 0)
        status = MUHTARI__EXIT_FAILURE;
    if (save.completed_frames != 0u && save_flush(&save, m) != 0 && status == 0)
        status = MUHTARI__EXIT_FAILURE;
    free(save.path);
    muhtari_destroy(m);
    free(video);
    free(audio);
    free(row);
    free(samples);
    free(state_buffer);
    free(capture.events);
    return status;
}

static int runner_main_utf8(int argc, char **argv)
{
    options opt;
    memset(&opt, 0, sizeof opt);
#ifdef MUHTARI__LADDER_CONTROL
    /* The control-only form takes exactly --ladder and one FILE. */
    if (argc == 3 && strcmp(argv[1], "--ladder") == 0 && strncmp(argv[2], "--", 2u) != 0) {
        return run_ladder_control(argv[2]);
    }
#endif
    int status = parse_options(argc, argv, &opt);
    if (status == MUHTARI__EXIT_DONE && !opt.printed) {
        int paths_supported = runner_path_arguments_supported(&opt);
        if (paths_supported < 0) {
            fprintf(stderr, "muhtari-run: out of memory validating Windows path arguments\n");
            status = MUHTARI__EXIT_FAILURE;
        } else if (paths_supported == 0) {
            status = usage("unsupported or malformed Windows path namespace");
        }
    }
    if (status == MUHTARI__EXIT_DONE && opt.probe != NULL) {
        status = probe(opt.probe);
    } else if (status == MUHTARI__EXIT_DONE && !opt.printed) {
        replay mv;
        memset(&mv, 0, sizeof mv);
        if (opt.movie != NULL) {
            status = read_movie(opt.movie, &mv);
        }
        if (status == MUHTARI__EXIT_DONE) {
            status = check_options(&opt, opt.movie != NULL ? &mv.header : NULL, mv.count);
        }
        if (status == MUHTARI__EXIT_DONE && mv.header.has_behaviour) {
            /* A movie from another behaviour revision may still replay
               the same; it is warned about once, not refused. */
            muhtari_versions v;
            memset(&v, 0, sizeof v);
            v.size = (uint32_t)sizeof v;
            (void)muhtari_get_versions(&v);
            if (mv.header.behaviour != v.behaviour_revision) {
                fprintf(stderr,
                        "muhtari-run: %s: behaviour %lu, this core's is %lu; replaying anyway\n",
                        opt.movie, (unsigned long)mv.header.behaviour,
                        (unsigned long)v.behaviour_revision);
            }
        }
        if (status == MUHTARI__EXIT_DONE) {
            muhtari__stop_install();
            status = run(&opt, opt.movie != NULL ? &mv : NULL);
        }
        free(mv.frames);
        free(mv.bytes);
    }
    free(opt.hash_frames);
    free(opt.dump_frames);
    free(opt.dump_paths);
    free(opt.state_outputs);
    free(opt.hash_state_frames);
    if (fflush(stdout) != 0) {
        fprintf(stderr, "muhtari-run: cannot write output\n");
        return MUHTARI__EXIT_FAILURE;
    }
    return status;
}

#ifdef _WIN32
#ifndef main
static char **runner_wide_arguments_to_utf8(int argc, wchar_t **argv)
{
    if (argc < 0 || (size_t)argc > SIZE_MAX / sizeof(char *))
        return NULL;
    char **utf8 = (char **)calloc((size_t)argc + 1u, sizeof *utf8);
    if (utf8 == NULL)
        return NULL;
    for (int i = 0; i < argc; i++) {
        int capacity =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argv[i], -1, NULL, 0, NULL, NULL);
        if (capacity <= 0) {
            for (int j = 0; j < i; j++)
                free(utf8[j]);
            free(utf8);
            return NULL;
        }
        utf8[i] = (char *)malloc((size_t)capacity);
        if (utf8[i] == NULL || WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argv[i], -1,
                                                   utf8[i], capacity, NULL, NULL) != capacity) {
            for (int j = 0; j <= i; j++)
                free(utf8[j]);
            free(utf8);
            return NULL;
        }
    }
    return utf8;
}

static void runner_free_utf8_arguments(int argc, char **argv)
{
    for (int i = 0; i < argc; i++)
        free(argv[i]);
    free(argv);
}

int wmain(int argc, wchar_t **argv)
{
    char **utf8 = runner_wide_arguments_to_utf8(argc, argv);
    if (utf8 == NULL) {
        fputs("muhtari-run: invalid Unicode command line\n", stderr);
        return MUHTARI__EXIT_FAILURE;
    }
    int status = runner_main_utf8(argc, utf8);
    runner_free_utf8_arguments(argc, utf8);
    return status;
}
#else
int main(int argc, char **argv)
{
    return runner_main_utf8(argc, argv);
}
#endif
#else
int main(int argc, char **argv)
{
    return runner_main_utf8(argc, argv);
}
#endif
