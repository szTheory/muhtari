/* The core library through its public header: muhtari-test-core <case>.
   The input, lag and memory cases also look inside the instance through
   src/internal.h, at what the public API does not show.
   Expected test-card values follow the card's rules as docs/ describes them,
   and the pinned hash was computed by an independent model of those rules,
   not by this code. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "audio_tables.h"
#include "muhtari.h"
#include "sha256.h"
#include "../alloc.h"
#include "../cart/images.h"
#include "../check.h"

#define WIDTH 320u
#define HEIGHT 242u
#define FRAME_BYTES (WIDTH * HEIGHT)
#define AUDIO_CAP 801u
#define WIDE 336u                  /* a pitch 16 bytes wider than a row */
#define PAD_BYTE 0xA5u             /* fill the core must leave alone */
#define AUDIO_SENTINEL 0x5A5A      /* sample the core must overwrite or leave alone */
#define COUNT_SENTINEL 0xDEADBEEFu /* audio_count before a call that must write it */

/* SHA-256 of the NTSC test card's 77,440 native colour bytes. */
#define PINNED_HASH "9eb011e22feb3f48da2c0abf3dd8d5236d4d0f5c0e67a732eb2172259e0a05c4"

/* One NTSC frame is 119,402 ticks; 48 kHz audio is 88 samples per 13,125
   ticks (A7800-AUDIO, timing table). */
#define TICKS_PER_FRAME 119402u
#define SAMPLES_PER_PERIOD 88u
#define TICKS_PER_PERIOD 13125u

static uint8_t video[FRAME_BYTES];
static uint8_t video2[FRAME_BYTES];
static uint8_t wide[WIDE * HEIGHT];
static int16_t audio[AUDIO_CAP + 1u];

/* The plain malloc allocator, as every host defines it. */
static void *test_alloc(void *user, size_t size)
{
    (void)user;
    return malloc(size);
}

static void test_free(void *user, void *ptr, size_t size)
{
    (void)user;
    (void)size;
    free(ptr);
}

static muhtari *make(void)
{
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = test_alloc;
    cfg.allocator.free = test_free;
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    return m;
}

/* Fills *io in place after a memset, so no padding is left unspecified. */
static void frame_io(muhtari_frame *io, uint8_t *v, uint32_t pitch, int16_t *a, uint32_t cap)
{
    memset(io, 0, sizeof *io);
    io->size = (uint32_t)sizeof *io;
    io->video = v;
    io->video_pitch = pitch;
    io->audio = a;
    io->audio_capacity = cap;
}

/* Runs one frame into the 320-pitch buffer v with full audio. */
static void run(muhtari *m, uint8_t *v)
{
    muhtari_frame io;
    int16_t pal_audio[962];
    int pal = m->effective_region == MUHTARI_REGION_PAL;
    frame_io(&io, v, WIDTH, pal ? pal_audio : audio, pal ? 962u : AUDIO_CAP);
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
}

static void hash_hex(const uint8_t *bytes, size_t len, char hex[65])
{
    muhtari__sha256 s;
    uint8_t digest[32];
    muhtari__sha256_init(&s);
    muhtari__sha256_update(&s, bytes, len);
    muhtari__sha256_final(&s, digest);
    muhtari__sha256_hex(digest, hex);
}

static void check_str(const char *what, const char *got, const char *want)
{
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "%s: expected %s, got %s\n", what, want, got);
        check_failures++;
    }
}

/* Frame 1 of a new instance hashes to the pinned value. */
static void test_pinned_hash(void)
{
    muhtari *m = make();
    run(m, video);
    char hex[65];
    hash_hex(video, FRAME_BYTES, hex);
    check_str("frame 1 sha256", hex, PINNED_HASH);
    muhtari_destroy(m);
}

/* The colour chart holds every value $00-$FF at least once. */
static void test_all_colours(void)
{
    uint32_t seen[256] = {0};
    muhtari *m = make();
    run(m, video);
    for (uint32_t i = 0; i < FRAME_BYTES; i++) {
        seen[video[i]]++;
    }
    for (uint32_t v = 0; v < 256u; v++) {
        if (seen[v] == 0u) {
            fprintf(stderr, "colour 0x%02x: expected at least 1 pixel, got 0\n", (unsigned)v);
            check_failures++;
        }
    }
    muhtari_destroy(m);
}

/* With no content the card is static: frame LONG_RUN (600, or 60 on short
   runs) equals frame 1. */
static void test_static(void)
{
    muhtari *m = make();
    char first[65], last[65];
    run(m, video);
    hash_hex(video, FRAME_BYTES, first);
    for (uint32_t f = 2; f <= LONG_RUN; f++) {
        run(m, video2);
    }
    hash_hex(video2, FRAME_BYTES, last);
    check_str("last frame sha256", last, first);
    muhtari_destroy(m);
}

/* Pixels on each side of every rule's edge. The rules apply in order, first
   match wins, with the chart's first row cy = (242 - 192) / 2 = 25. */
static void test_boundaries(void)
{
    static const struct {
        uint32_t x, y;
        uint8_t want;
    } px[] = {
        {0, 0, 0x0F},     /* corner block */
        {7, 7, 0x0F},     /* corner block, last pixel */
        {8, 8, 0x08},     /* overscan line, just past the corner block */
        {319, 100, 0x0F}, /* right border */
        {100, 241, 0x0F}, /* bottom border */
        {100, 8, 0x08},   /* first overscan line */
        {100, 231, 0x08}, /* last overscan line, h - 11 */
        {100, 24, 0x46},  /* red band, last row above the chart */
        {100, 25, 0x03},  /* chart, first row: hue 0, luma (100 - 48) / 14 */
        {48, 25, 0x00},   /* chart, first cell */
        {61, 25, 0x00},   /* chart, first cell's last column */
        {62, 25, 0x01},   /* chart, second cell */
        {271, 216, 0xFF}, /* chart, last cell */
        {47, 25, 0x00},   /* 1x1 checker: (47 ^ 25) & 1 = 0 */
        {47, 26, 0x0F},   /* 1x1 checker: (47 ^ 26) & 1 = 1 */
        {272, 25, 0x0F},  /* 2x1 checker: (136 ^ 25) & 1 = 1 */
        {273, 25, 0x0F},  /* 2x1 checker: the pair's second pixel */
        {274, 25, 0x00},  /* 2x1 checker: (137 ^ 25) & 1 = 0 */
        {100, 217, 0xC6}, /* green band, first row below the chart */
    };
    muhtari *m = make();
    run(m, video);
    for (size_t i = 0; i < sizeof px / sizeof px[0]; i++) {
        uint8_t got = video[px[i].y * WIDTH + px[i].x];
        if (got != px[i].want) {
            fprintf(stderr, "pixel (%u,%u): expected 0x%02x, got 0x%02x\n", (unsigned)px[i].x,
                    (unsigned)px[i].y, (unsigned)px[i].want, (unsigned)got);
            check_failures++;
        }
    }
    muhtari_destroy(m);
}

/* At pitch 336 each row's 16 padding bytes stay untouched and its 320 pixels
   equal the pitch-320 render. */
static void test_pitch_336(void)
{
    muhtari *m = make();
    run(m, video);
    memset(wide, (int)PAD_BYTE, sizeof wide);
    muhtari_frame io;
    frame_io(&io, wide, WIDE, audio, AUDIO_CAP);
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    for (uint32_t y = 0; y < HEIGHT; y++) {
        const uint8_t *row = wide + (size_t)y * WIDE;
        if (memcmp(row, video + (size_t)y * WIDTH, WIDTH) != 0) {
            fprintf(stderr, "row %u: expected the pitch-320 row, got different pixels\n",
                    (unsigned)y);
            check_failures++;
        }
        for (uint32_t x = WIDTH; x < WIDE; x++) {
            if (row[x] != PAD_BYTE) {
                fprintf(stderr, "row %u byte %u: expected padding 0x%02x, got 0x%02x\n",
                        (unsigned)y, (unsigned)x, PAD_BYTE, (unsigned)row[x]);
                check_failures++;
            }
        }
    }
    muhtari_destroy(m);
}

/* Each refused call returns its status and changes no state, and one refused
   after its size tag is accepted writes audio_count as zero: the following
   valid frames give the counts an untouched instance gives, 800 then 801. */
static void test_audio_validate(void);
static void load_audio_program(muhtari *m);

static void test_validate_first(void)
{
    test_audio_validate();
    muhtari *m = make();
    muhtari_frame io;
    frame_io(&io, video, WIDTH, audio, AUDIO_CAP);

    CHECK_EQ_U64(muhtari_run_frame(NULL, &io), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_run_frame(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);

    frame_io(&io, video, 319u, audio, AUDIO_CAP);
    io.audio_count = COUNT_SENTINEL;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(io.audio_count, 0);

    /* Large enough for 242 rows at pitch 65537, so a core that wrongly
       accepts that pitch fails this check instead of overrunning memory. */
    uint8_t *big = (uint8_t *)malloc((size_t)65537u * HEIGHT);
    CHECK(big != NULL);
    if (big != NULL) {
        frame_io(&io, big, 65537u, audio, AUDIO_CAP);
        io.audio_count = COUNT_SENTINEL;
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_ARGUMENT);
        CHECK_EQ_U64(io.audio_count, 0);
    }

    /* Frame 1 needs 800 samples. */
    frame_io(&io, video, WIDTH, audio, 799u);
    io.audio_count = COUNT_SENTINEL;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_U64(io.audio_count, 0);

    frame_io(&io, video, WIDTH, audio, 800u);
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(io.audio_count, 800);

    /* Frame 2 needs 801. */
    frame_io(&io, video, WIDTH, audio, 800u);
    io.audio_count = COUNT_SENTINEL;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_U64(io.audio_count, 0);

    /* No video and no audio is a valid frame; it still advances the audio. */
    frame_io(&io, NULL, 0u, NULL, 0u);
    io.audio_count = COUNT_SENTINEL;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(io.audio_count, 801);

    /* The largest pitch is accepted. */
    if (big != NULL) {
        frame_io(&io, big, 65536u, NULL, 0u);
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(io.audio_count, 800);
        CHECK_EQ_HEX(big[(size_t)241u * 65536u + 319u], 0x0F);
        free(big);
    }
    muhtari_destroy(m);
}

/* Every frame writes 800 or 801 zero samples, alternating from 800, 801, and
   the total never drifts: N frames give floor(N * 119402 * 88 / 13125). */
/* Cumulative production step response; the 88 sample alignments exhaust
   integer tick positions since gcd(88,13125)=1. Summation by parts turns
   arbitrary bounded levels into finite differences of these steps. */
static int64_t synth_step(uint32_t n, uint32_t tick, int32_t cumulative[13125][16])
{
    uint32_t q = tick * 88u / 13125u;
    uint32_t phase = tick * 88u % 13125u;
    if (n < q) {
        return 0;
    }
    return n - q >= 16u ? MUHTARI__SYNTH_Q23 : cumulative[phase][n - q];
}

static void test_synth_bound(void)
{
    static int32_t cumulative[13125][16];
    int64_t cmax = 0;
    for (uint32_t phase = 0; phase < 13125u; phase++) {
        int32_t c[16];
        int32_t sum = 0;
        muhtari__synth_coefficients(phase, c);
        for (unsigned j = 0; j < 16u; j++) {
            sum += c[j];
            cumulative[phase][j] = sum;
            int64_t magnitude = c[j] < 0 ? -(int64_t)c[j] : c[j];
            cmax = magnitude > cmax ? magnitude : cmax;
        }
        CHECK_EQ_U64(sum, 8388608);
    }
    int64_t positive = 0, negative = 0;
    muhtari *adverse = make();
    for (uint32_t n = 100u; n < 188u; n++) {
        int64_t p = 0, minus = 0;
        uint32_t first_tick = (n - 17u) * 13125u / 88u;
        uint32_t last_tick = ((n + 1u) * 13125u + 87u) / 88u - 1u;
        for (uint32_t tick = first_tick; tick <= last_tick; tick++) {
            int64_t w = synth_step(n, tick, cumulative) - synth_step(n, tick + 1u, cumulative);
            if (w >= 0) {
                p += w;
            } else {
                minus -= w;
            }
        }
        CHECK_EQ_U64(p - minus, MUHTARI__SYNTH_Q23);
        positive = p > positive ? p : positive;
        negative = minus > negative ? minus : negative;
        /* Construct each extremizing 0/M level sequence and pass it
           through production event ordering, ring and blocker as well. */
        for (unsigned sign = 0; sign < 2u; sign++) {
            muhtari__synth_reset(adverse, 0u, 0u);
            for (uint32_t tick = first_tick; tick <= last_tick; tick++) {
                int64_t w = synth_step(n, tick, cumulative) - synth_step(n, tick + 1u, cumulative);
                uint16_t raw = (uint16_t)((sign == 0u ? w > 0 : w < 0) ? 15u : 0u);
                muhtari__synth_level(adverse, tick, 0u, raw);
                muhtari__synth_level(adverse, tick, 1u, raw);
            }
            CHECK_EQ_U64(muhtari__synth_render(adverse, last_tick + 1u, NULL), n + 1u);
            CHECK_EQ_U64(adverse->synth.integrator_q23,
                         (sign == 0u ? p : -minus) * MUHTARI__SYNTH_MAX_LEVEL);
            CHECK_EQ_U64(adverse->synth.clipped_samples, 0);
        }
    }
    muhtari_destroy(adverse);
    CHECK_EQ_U64(cmax, 7283992);
    CHECK_EQ_U64(positive, 10865505);
    CHECK_EQ_U64(negative, 2476897);
    CHECK_EQ_U64(positive + negative, 13342402);
    /* 29203.6 is below 32767*10^(-1/20). One whole PCM LSB covers both
       the blocker feedback's <1/(1-R) Q30 units and final half-LSB. */
    CHECK(((positive + negative) * MUHTARI__SYNTH_MAX_LEVEL + MUHTARI__SYNTH_Q23) * 5 <=
          INT64_C(146018) * MUHTARI__SYNTH_Q23);
    int64_t pending = INT64_C(16) * 150 * MUHTARI__SYNTH_MAX_LEVEL * cmax;
    CHECK_EQ_U64(pending, INT64_C(320961823488000));
    CHECK(pending < (INT64_C(1) << 49));
    CHECK(pending + positive * MUHTARI__SYNTH_MAX_LEVEL < (INT64_C(1) << 50));
    CHECK(positive * MUHTARI__SYNTH_MAX_LEVEL < (INT64_C(1) << 38));
    CHECK(3 * positive * MUHTARI__SYNTH_MAX_LEVEL * 128 < (INT64_C(1) << 47));
    CHECK_EQ_U64(13124u * MUHTARI__SYNTH_PHASES, 839936u);
    CHECK(13124u * MUHTARI__SYNTH_PHASES < (1u << 20));
    CHECK_EQ_U64(MUHTARI__SYNTH_OVERSHOOT_TICKS, 20730u);
    CHECK_EQ_U64(MUHTARI__SYNTH_CARRY_SAMPLES, 139u);
    CHECK_EQ_U64(801u + MUHTARI__SYNTH_CARRY_SAMPLES, 940u);
    CHECK_EQ_U64(MUHTARI__SYNTH_PCM_CAPACITY, 1103u);
    CHECK(positive * MUHTARI__SYNTH_MAX_LEVEL * 128 < (INT64_C(1) << 45));
    CHECK((MUHTARI__SYNTH_Q30 - 1) * INT64_C(1070934451) < (INT64_C(1) << 60));
}

/* Independent test-only exponential series, avoiding a new analysis library.
   Forty terms on [-2.451,0] make error far below one Q24 table LSB. */
static double synth_test_exp(double x)
{
    double total = 1, term = 1;
    for (unsigned k = 1; k <= 40u; k++) {
        term *= x / k;
        total += term;
    }
    return total;
}

static void test_synth_mix(void)
{
    CHECK_EQ_U64(sizeof muhtari__synth_kernel, 4096);
    uint64_t max_current = (uint64_t)MUHTARI__MIX_Q24 * MUHTARI__TIA_CURRENT +
                           2u * (uint64_t)muhtari__pokey_mix[824] * MUHTARI__POKEY_CURRENT;
    CHECK(max_current < (UINT64_C(1) << 34));
    CHECK(max_current * MUHTARI__SYNTH_MAX_LEVEL < (UINT64_C(1) << 49));
    CHECK(2u * (uint64_t)muhtari__pokey_mix[824] * MUHTARI__POKEY_CURRENT * MUHTARI__CART_GAIN_Q12 <
          (UINT64_C(1) << 49));
    for (unsigned row = 0; row < MUHTARI__SYNTH_PHASES; row++) {
        int32_t sum = 0;
        for (unsigned tap = 0; tap < 16u; tap++) {
            sum += muhtari__synth_kernel[row][tap];
        }
        CHECK_EQ_U64(sum, 8388608);
    }
    CHECK_EQ_U64(muhtari__synth_kernel[0][15], 0);
    CHECK_EQ_U64(sizeof muhtari__tia_mix / sizeof muhtari__tia_mix[0], 31);
    CHECK_EQ_U64(sizeof muhtari__pokey_mix / sizeof muhtari__pokey_mix[0], 825);
    for (unsigned n = 0; n <= 30u; n++) {
        uint32_t expected =
            (uint32_t)(((uint64_t)2u * n * MUHTARI__MIX_Q24 + (n + 30u) / 2u) / (n + 30u));
        CHECK_EQ_U64(muhtari__tia_mix[n], expected);
        if (n > 0u) {
            CHECK(muhtari__tia_mix[n] > muhtari__tia_mix[n - 1u]);
        }
    }
    CHECK_EQ_U64(muhtari__tia_mix[30], MUHTARI__MIX_Q24);
    CHECK_EQ_U64(muhtari__pokey_mix[0], 0);
    for (unsigned n = 0; n <= 824u; n++) {
        double x = (double)n / 824;
        double curve =
            2.171 * (x <= 0.14 ? x : 0.14 + (1 - synth_test_exp(-2.85 * (x - 0.14))) / 2.85);
        uint32_t expected = (uint32_t)(curve * MUHTARI__MIX_Q24 + 0.5);
        CHECK_EQ_U64(muhtari__pokey_mix[n], expected);
        if (n > 0u) {
            CHECK(muhtari__pokey_mix[n] > muhtari__pokey_mix[n - 1u]);
        }
    }
    CHECK_EQ_U64(muhtari__pokey_mix[206], 8538596);
    CHECK_EQ_U64(muhtari__pokey_mix[824], 16777645);
    /* At the adopted node, one maximum channel is 2.1 times TIA full
       current (unmeasured cartridge loading remains model uncertainty). */
    uint64_t ratio = (uint64_t)muhtari__pokey_mix[206] * MUHTARI__POKEY_CURRENT * 1000u /
                     ((uint64_t)muhtari__tia_mix[30] * MUHTARI__TIA_CURRENT);
    CHECK(ratio >= 2047u && ratio <= 2049u);

    muhtari *m = make();
    for (uint8_t chips = 0; chips <= 2u; chips++) {
        muhtari__synth_reset(m, 0u, chips);
        for (unsigned source = 2u; source < 2u + 4u * chips; source++) {
            muhtari__synth_level(m, 0u, source, 206u);
        }
        CHECK_EQ_U64(muhtari__synth_render(m, 1u, NULL), 0);
        CHECK_EQ_U64(m->synth.mixed_level, chips == 0u ? 0u : chips == 1u ? 14705u : 16331u);
        muhtari__synth_level(m, 1u, 0u, 15u);
        muhtari__synth_level(m, 1u, 1u, 15u);
        CHECK_EQ_U64(muhtari__synth_render(m, 2u, NULL), 0);
        CHECK_EQ_U64(m->synth.mixed_level, MUHTARI__SYNTH_MAX_LEVEL);

        /* Adverse full-range one-tick transitions, then slower ringing
           steps, including long DC holds and the ring-wrap boundaries. */
        for (uint32_t tick = 2u; tick < 100000u; tick++) {
            uint32_t period = tick < 12000u ? 1u : tick < 40000u ? 149u : 4093u;
            if (tick % period == 0u) {
                uint16_t high = (uint16_t)((tick / period) & 1u);
                muhtari__synth_level(m, tick, 0u, (uint16_t)(high * 15u));
                muhtari__synth_level(m, tick, 1u, (uint16_t)(high * 15u));
                for (unsigned source = 2u; source < 2u + 4u * chips; source++) {
                    muhtari__synth_level(m, tick, source, (uint16_t)(high * 206u));
                }
            }
            if (tick % 13125u == 0u) {
                CHECK_EQ_U64(muhtari__synth_render(m, tick, NULL), 88u);
            }
        }
        (void)muhtari__synth_render(m, 100000u, NULL);
        CHECK_EQ_U64(m->synth.clipped_samples, 0);
        CHECK(m->synth.pre_clip_peak > 10000u && m->synth.pre_clip_peak <= 29203u);
        CHECK(m->synth.kernel_adds_per_sample <= 150u);
    }
    muhtari_destroy(m);
}

static void test_cart_audio(void);
static void test_cart_irq(void);

static void test_silence(void)
{
    static const uint32_t first[4] = {800, 801, 800, 801};
    muhtari *m = make();
    muhtari_frame io;
    uint64_t total = 0;
    for (uint32_t f = 1; f <= 13125u; f++) {
        for (uint32_t i = 0; i <= AUDIO_CAP; i++) {
            audio[i] = AUDIO_SENTINEL;
        }
        frame_io(&io, NULL, 0u, audio, AUDIO_CAP);
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
        if (f <= 4u) {
            CHECK_EQ_U64(io.audio_count, first[f - 1u]);
        }
        CHECK(io.audio_count == 800u || io.audio_count == 801u);
        for (uint32_t i = 0; i < io.audio_count && i < AUDIO_CAP; i++) {
            if (audio[i] != 0) {
                fprintf(stderr, "frame %u sample %u: expected 0, got %d\n", (unsigned)f,
                        (unsigned)i, (int)audio[i]);
                check_failures++;
                break;
            }
        }
        CHECK_EQ_HEX((uint16_t)audio[AUDIO_CAP], AUDIO_SENTINEL);
        if (io.audio_count == 800u) {
            CHECK_EQ_HEX((uint16_t)audio[800], AUDIO_SENTINEL);
        }
        total += io.audio_count;
    }
    CHECK_EQ_U64(total, (uint64_t)13125u * TICKS_PER_FRAME * SAMPLES_PER_PERIOD / TICKS_PER_PERIOD);

    /* Exercise the shipped reconstruction separately from the silent card. */
    muhtari__synth_reset(m, 0u, 0u);
    muhtari__synth_level(m, 0u, 0u, 15u);
    uint32_t reconstructed = muhtari__synth_render(m, 13125u, audio);
    CHECK_EQ_U64(reconstructed, 88u);
    int nonzero = 0;
    for (uint32_t i = 0; i < reconstructed; i++) {
        nonzero |= audio[i] != 0;
    }
    CHECK(nonzero);
    /* Half the TIA DAC sum produces 2n/(n+30)=2/3 of full current,
       rather than half the PCM level (A7800-AUDIO section 3). */
    CHECK_EQ_U64(m->synth.mixed_level, 12240);
    /* Literal magnitudes cover both signs, even ties, odd divisors and
       interpolation/PCM bounds from docs/hardware/audio.md. */
    static const struct {
        int64_t value, divisor, expected;
    } rounding[] = {
        {0, 2, 0},
        {0, 13125, 0},
        {12, 4, 3},
        {9, 4, 2},
        {10, 4, 3},
        {11, 4, 3},
        {4, 3, 1},
        {5, 3, 2},
        {6, 3, 2},
        {6562, 13125, 0},
        {6563, 13125, 1},
        {95595111007, 13125, 7283437},
        {95595111008, 13125, 7283437},
        {35183835217919, 1073741824, 32767},
        {35183835217920, 1073741824, 32768},
        {35183835217921, 1073741824, 32768},
        {35184372088831, 1073741824, 32768},
        {35184372088832, 1073741824, 32768},
        {35184372088833, 1073741824, 32768},
    };
    for (unsigned i = 0; i < sizeof rounding / sizeof rounding[0]; i++) {
        CHECK_EQ_U64(muhtari__synth_round(rounding[i].value, rounding[i].divisor),
                     rounding[i].expected);
        CHECK_EQ_U64(muhtari__synth_round(-rounding[i].value, rounding[i].divisor),
                     -rounding[i].expected);
    }
    int16_t continuous[176], partitioned[176];
    muhtari *other = make();
    muhtari__synth_reset(m, 0u, 0u);
    muhtari__synth_reset(other, 0u, 0u);
    static const uint32_t events[] = {0u, 149u, 150u, 2387u, 13124u, 13125u, 19000u};
    uint32_t written = 0;
    for (unsigned i = 0; i < sizeof events / sizeof events[0]; i++) {
        uint16_t level = (uint16_t)((i & 1u) == 0u ? 15u : 0u);
        muhtari__synth_level(m, events[i], 0u, level);
        muhtari__synth_level(other, events[i], 0u, level);
        written += muhtari__synth_render(other, events[i], partitioned + written);
    }
    CHECK_EQ_U64(muhtari__synth_render(m, 26250u, continuous), 176u);
    written += muhtari__synth_render(other, 26250u, partitioned + written);
    CHECK_EQ_U64(written, 176u);
    CHECK(memcmp(continuous, partitioned, sizeof continuous) == 0);
    CHECK(memcmp(m->synth.impulse, other->synth.impulse, sizeof m->synth.impulse) == 0);
    CHECK_EQ_U64(m->synth.integrator_q23, other->synth.integrator_q23);
    CHECK_EQ_U64(m->synth.blocker_q30, other->synth.blocker_q30);
    muhtari_destroy(other);
    /* CPU catch-up may queue future PCM. Drain only the logical prefix;
       discarded output must leave byte-identical future samples. */
    other = make();
    muhtari__synth_reset(m, 0u, 0u);
    muhtari__synth_reset(other, 0u, 0u);
    uint32_t future = 13125u + MUHTARI__SYNTH_OVERSHOOT_TICKS;
    for (uint32_t tick = 0; tick <= future; tick += 17u) {
        uint16_t raw = (uint16_t)((tick / 17u & 1u) * 15u);
        muhtari__synth_level(m, tick, 0u, raw);
        muhtari__synth_level(other, tick, 0u, raw);
    }
    CHECK_EQ_U64(muhtari__synth_render(m, 13125u, continuous), 88);
    CHECK_EQ_U64(muhtari__synth_render(other, 13125u, NULL), 88);
    CHECK(m->synth.carry_high_water > 0u);
    CHECK(m->synth.carry_high_water <= MUHTARI__SYNTH_CARRY_SAMPLES);
    uint32_t tail = muhtari__synth_render(m, future, continuous);
    CHECK_EQ_U64(muhtari__synth_render(other, future, partitioned), tail);
    CHECK(memcmp(continuous, partitioned, (size_t)tail * sizeof continuous[0]) == 0);
    muhtari_destroy(other);
    /* A boundary event is still pending after the completed half-open
       prefix: all 88 samples are silent, the next interval starts its step. */
    muhtari__synth_reset(m, 0u, 0u);
    muhtari__synth_level(m, 13125u, 0u, 15u);
    CHECK_EQ_U64(muhtari__synth_render(m, 13125u, continuous), 88u);
    CHECK_EQ_U64(m->synth.pending, 1u);
    CHECK_EQ_U64(m->synth.mixed_level, 0u);
    for (unsigned i = 0u; i < 88u; i++) {
        CHECK_EQ_U64(continuous[i], 0u);
    }
    CHECK_EQ_U64(muhtari__synth_render(m, 13275u, partitioned), 1u);
    CHECK_EQ_U64(m->synth.pending, 0u);
    CHECK(partitioned[0] != 0);
    test_synth_bound();
    test_synth_mix();
    test_cart_audio();
    test_cart_irq();
    muhtari_destroy(m);
}

/* A buffer for one size-tagged struct and 16 bytes past it, aligned for any
   of them. The cart info is the largest, and its +8 cases need 8 more. */
#define TAIL 16u
typedef union tagged {
    muhtari_config config;
    muhtari_versions versions;
    muhtari_info info;
    muhtari_frame frame;
    muhtari_cart_info cart;
    uint8_t bytes[sizeof(muhtari_cart_info) + TAIL + 8u];
} tagged;

/* Each size-tag case for one struct, through call(), which runs the call
   that takes it. ours is the struct's sizeof, which is also its first-release
   size. An output must write no byte past min(size, ours). */
static void size_cases(const char *name, uint32_t ours, int is_output,
                       muhtari_status (*call)(tagged *t, muhtari *m), muhtari *m)
{
    static const struct {
        int32_t delta;    /* size = ours + delta */
        uint32_t nonzero; /* offset past ours of a nonzero tail byte, or 0 for none */
        muhtari_status want;
    } cases[] = {
        {-4, 0, MUHTARI_STATUS_ERR_STRUCT_SIZE},
        {-1, 0, MUHTARI_STATUS_ERR_STRUCT_SIZE},
        {0, 0, MUHTARI_STATUS_OK},
        {8, 0, MUHTARI_STATUS_OK},
        {8, 1, MUHTARI_STATUS_ERR_STRUCT_SIZE},
        {8, 8, MUHTARI_STATUS_ERR_STRUCT_SIZE},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        tagged t;
        memset(&t, 0, sizeof t);
        uint32_t size = (uint32_t)((int32_t)ours + cases[i].delta);
        /* Bytes past the declared size are a sentinel no call may touch. */
        memset(t.bytes + size, 0xA5, sizeof t.bytes - size);
        memcpy(t.bytes, &size, sizeof size);
        if (cases[i].nonzero != 0u) {
            t.bytes[ours + cases[i].nonzero - 1u] = 0x01u;
        }
        tagged before = t;
        muhtari_status got = call(&t, m);
        muhtari_status want = cases[i].want;
        if (strcmp(name, "info") == 0 && size >= MUHTARI__INFO_SIZE_FIRST && size <= ours) {
            want = MUHTARI_STATUS_OK;
        }
        if (strcmp(name, "versions") == 0 && size >= MUHTARI__VERSIONS_SIZE_FIRST && size <= ours) {
            want = MUHTARI_STATUS_OK;
        }
        if (got != want) {
            fprintf(stderr, "%s size %u (tail byte %u): expected status %u, got %u\n", name,
                    (unsigned)size, (unsigned)cases[i].nonzero, (unsigned)want, (unsigned)got);
            check_failures++;
        }
        uint32_t keep = got != MUHTARI_STATUS_OK || !is_output ? 0u : (size < ours ? size : ours);
        for (uint32_t b = keep; b < sizeof t.bytes; b++) {
            /* An input struct's fields are the caller's; only a frame's
               audio_count is written back, and only on success. */
            if (b < ours && !is_output && got == MUHTARI_STATUS_OK) {
                continue;
            }
            if (t.bytes[b] != before.bytes[b]) {
                fprintf(stderr, "%s size %u: byte %u changed from 0x%02x to 0x%02x\n", name,
                        (unsigned)size, (unsigned)b, (unsigned)before.bytes[b],
                        (unsigned)t.bytes[b]);
                check_failures++;
                break;
            }
        }
    }
    /* A garbage tag far past the buffer is refused before any byte past the
       tag is read, and nothing is written. */
    tagged t;
    memset(&t, 0, sizeof t);
    uint32_t garbage = 0xFFFFFFFFu;
    memcpy(t.bytes, &garbage, sizeof garbage);
    tagged before = t;
    muhtari_status got = call(&t, m);
    if (got != MUHTARI_STATUS_ERR_STRUCT_SIZE) {
        fprintf(stderr, "%s size 0xFFFFFFFF: expected status %u, got %u\n", name,
                (unsigned)MUHTARI_STATUS_ERR_STRUCT_SIZE, (unsigned)got);
        check_failures++;
    }
    CHECK(memcmp(t.bytes, before.bytes, sizeof t.bytes) == 0);
}

static muhtari_status call_versions(tagged *t, muhtari *m)
{
    (void)m;
    return muhtari_get_versions(&t->versions);
}

static muhtari_status call_info(tagged *t, muhtari *m)
{
    return muhtari_get_info(m, &t->info);
}

static muhtari_status call_frame(tagged *t, muhtari *m)
{
    return muhtari_run_frame(m, &t->frame);
}

/* A clean A78 header over a 4 KiB linear body, for the probe's size tags. */
static uint8_t probe_image[128 + 4096];

static muhtari_status call_probe(tagged *t, muhtari *m)
{
    (void)m;
    return muhtari_probe(probe_image, sizeof probe_image, &t->cart);
}

static muhtari_status call_config(tagged *t, muhtari *m)
{
    (void)m;
    /* The hooks are the test's own input; put the bytes back afterwards so
       only a write by the core would show. */
    muhtari_allocator saved = t->config.allocator;
    t->config.allocator.alloc = test_alloc;
    t->config.allocator.free = test_free;
    muhtari *made = NULL;
    muhtari_status st = muhtari_create(&t->config, &made);
    muhtari_destroy(made);
    t->config.allocator = saved;
    return st;
}

static void test_size_tags(void)
{
    muhtari *m = make();
    size_cases("config", (uint32_t)sizeof(muhtari_config), 0, call_config, m);
    size_cases("versions", (uint32_t)sizeof(muhtari_versions), 1, call_versions, m);
    size_cases("info", (uint32_t)sizeof(muhtari_info), 1, call_info, m);
    size_cases("frame", (uint32_t)sizeof(muhtari_frame), 0, call_frame, m);
    probe_image[0] = 3u;
    memcpy(probe_image + 1, "ATARI7800", 9);
    probe_image[51] = 0x10u; /* size field 4096 */
    size_cases("cart_info", (uint32_t)sizeof(muhtari_cart_info), 1, call_probe, m);

    /* An output's own fields are written: the size stays the caller's. */
    muhtari_info info;
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    CHECK_EQ_U64(muhtari_get_info(m, &info), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(info.size, sizeof info);
    CHECK_EQ_U64(info.width, WIDTH);
    muhtari_destroy(m);
}

/* create requires both hooks, reports a failed allocation without touching the
   out pointer, and destroy hands free the size alloc was given. */
static void test_allocator(void)
{
    alloc_counts c;
    memset(&c, 0, sizeof c);
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.user = &c;
    muhtari *const marker = (muhtari *)&c;
    muhtari *m = marker;

    CHECK_EQ_U64(muhtari_create(NULL, &m), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_create(&cfg, NULL), MUHTARI_STATUS_ERR_ARGUMENT);

    cfg.allocator.free = count_free;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_ERR_ARGUMENT);
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(c.allocs, 0);
    CHECK(m == marker);

    cfg.allocator.free = count_free;
    c.fail_from = 1u;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_ERR_NO_MEMORY);
    CHECK_EQ_U64(c.allocs, 1);
    CHECK(m == marker);

    c.fail_from = 0u;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    CHECK(m != marker && m != NULL);
    muhtari_destroy(m);
    CHECK_EQ_U64(c.frees, 1);
    CHECK_EQ_U64(c.free_size, c.alloc_size);
    CHECK(c.alloc_size > 0u);

    muhtari_destroy(NULL);

    /* Exercise the exact-size judge's fault path, and prove delayed poison
       remains readable until the test explicitly releases it. */
    cfg = alloc_config(&c);
    c.check_sizes = c.poison_frees = 1u;
    uint8_t *owned = count_alloc(&c, 13u);
    CHECK(owned != NULL);
    if (owned != NULL) {
        memset(owned, 0x56, 13u);
        count_free(&c, owned, 12u);
        CHECK_EQ_U64(c.size_errors, 1u);
        CHECK_EQ_U64(c.live_bytes, 0u);
        for (unsigned i = 0u; i < 13u; i++)
            CHECK_EQ_U64(owned[i], 0xDDu);
        count_release_retired(&c);
    }
}

/* The frame, rate and audio constants hosts size their output from, and the
   interface numbers. Zero means absent for api, abi and behaviour_revision,
   which start at 1; library_major is legitimately 0 before 1.0, so the
   library version is not checked here. */
static void test_info(void)
{
    muhtari *m = make();
    muhtari_info info;
    memset(&info, 0, sizeof info);
    info.size = (uint32_t)sizeof info;
    CHECK_EQ_U64(muhtari_get_info(NULL, &info), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_info(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_info(m, &info), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(info.width, 320);
    CHECK_EQ_U64(info.height, 242);
    CHECK_EQ_U64(info.fps_num, 39375000);
    CHECK_EQ_U64(info.fps_den, 656711);
    CHECK_EQ_U64(info.par_num, 6);
    CHECK_EQ_U64(info.par_den, 7);
    CHECK_EQ_U64(info.sample_rate_num, 48000);
    CHECK_EQ_U64(info.sample_rate_den, 1);
    CHECK_EQ_U64(info.max_audio_samples, 801);

    muhtari_versions v;
    memset(&v, 0, sizeof v);
    v.size = (uint32_t)sizeof v;
    CHECK_EQ_U64(muhtari_get_versions(NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_versions(&v), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(v.api, MUHTARI_API_VERSION);
    CHECK_EQ_U64(v.api, 8);
    CHECK_EQ_U64(v.abi, 1);
    CHECK_EQ_U64(v.behaviour_revision, 9u);
    muhtari_destroy(m);
}

/* After create the core never allocates: one alloc at create, none in
   LONG_RUN frames, one free at destroy. */
static void retail_lifecycle(void);
static void battery_allocation_lifecycle(void);
static void extended_safety(void);
static void expansion_noalloc(void);

static void test_no_alloc_after_load(void)
{
    static uint8_t state_bytes[307932u];
    static uint8_t expected_video[FRAME_BYTES];
    static int16_t expected_audio[962u];
    alloc_counts c;
    memset(&c, 0, sizeof c);
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = count_alloc;
    cfg.allocator.free = count_free;
    cfg.allocator.user = &c;
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(c.allocs, 1);
    for (uint32_t f = 0; f < LONG_RUN; f++) {
        muhtari_input_ex in;
        memset(&in, 0, sizeof in);
        in.size = (uint32_t)sizeof in;
        CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
        run(m, video);
    }
    CHECK_EQ_U64(c.allocs, 1);
    CHECK_EQ_U64(c.frees, 0);
    load_audio_program(m);
    CHECK_EQ_U64(c.allocs, 2);
    for (uint32_t f = 0; f < LONG_RUN; f++) {
        run(m, NULL);
    }
    CHECK(m->synth.pre_clip_peak > 0u);

    size_t state_size = muhtari__state_payload_size(m);
    CHECK_EQ_U64(state_size, 10908u + m->cart.info.ram_size + m->battery.bytes);
    if (state_size <= sizeof state_bytes) {
        muhtari *peer = make();
        load_audio_program(peer);
        run(peer, NULL);
        static muhtari peer_before;
        static uint8_t peer_storage[8192u];
        memcpy(&peer_before, peer, sizeof peer_before);
        memcpy(peer_storage, peer->cart.rom, peer->cart.allocation_bytes);

        const size_t mailbox = 0x345u;
        m->ram[mailbox] = 0x5Au;
        uint64_t saved_frames = m->frames;
        c.fail_from = c.allocs + 1u;
        CHECK(muhtari__state_payload_write(m, state_bytes, state_size));
        CHECK(muhtari__state_payload_validate(m, state_bytes, state_size));

        muhtari_frame io;
        frame_io(&io, expected_video, WIDTH, audio, AUDIO_CAP);
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
        uint32_t expected_audio_count = io.audio_count;
        memcpy(expected_audio, audio, (size_t)expected_audio_count * sizeof audio[0]);

        m->ram[mailbox] = 0xA6u;
        muhtari__state_payload_apply(m, state_bytes, state_size);
        CHECK_EQ_U64(m->frames, saved_frames);
        CHECK_EQ_HEX(m->ram[mailbox], 0x5Au);
        frame_io(&io, video, WIDTH, audio, AUDIO_CAP);
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(io.audio_count, expected_audio_count);
        CHECK(memcmp(video, expected_video, sizeof expected_video) == 0);
        CHECK(memcmp(audio, expected_audio, (size_t)expected_audio_count * sizeof audio[0]) == 0);
        CHECK(memcmp(peer, &peer_before, sizeof peer_before) == 0);
        CHECK(memcmp(peer->cart.rom, peer_storage, peer->cart.allocation_bytes) == 0);
        CHECK_EQ_U64(c.allocs, 2u);
        CHECK_EQ_U64(c.frees, 0u);
        c.fail_from = 0u;
        muhtari_destroy(peer);
    }
    CHECK_EQ_U64(c.allocs, 2);
    CHECK_EQ_U64(c.frees, 0);
    muhtari_destroy(m);
    CHECK_EQ_U64(c.allocs, 2);
    CHECK_EQ_U64(c.frees, 2);
    retail_lifecycle();
    battery_allocation_lifecycle();
    extended_safety();
    expansion_noalloc();
}

/* A 4 KiB linear cartridge built in memory: an A78 version 3 header with
   ProLine on both ports and the TV byte tv, over a body that runs program,
   n bytes at $F000, which the reset vector points at. */
#define CART_BODY 4096u
#define CART_SIZE (IMAGES_HEADER + CART_BODY)

static void make_cart(uint8_t *buf, const uint8_t *program, size_t n, uint8_t tv)
{
    images_header(buf, 3u, "Core", CART_BODY, 0u);
    buf[57] = tv;
    uint8_t *body = buf + IMAGES_HEADER;
    memset(body, 0xEA, CART_BODY); /* NOP */
    memcpy(body, program, n);
    body[CART_BODY - 4u] = 0x00u; /* reset vector $F000 */
    body[CART_BODY - 3u] = 0xF0u;
}

/* The programs: each loops at $F000 forever. */
static const uint8_t prog_idle[] = {0x4C, 0x00, 0xF0};                    /* JMP $F000 */
static const uint8_t prog_count[] = {0xEE, 0x00, 0x18, 0x4C, 0x00, 0xF0}; /* INC $1800 */
static const uint8_t prog_swcha[] = {0xAD, 0x80, 0x02, 0x4C, 0x00, 0xF0}; /* LDA $0280 */
static const uint8_t prog_inpt4[] = {0xA5, 0x0C, 0x4C, 0x00, 0xF0};       /* LDA $0C */

static uint8_t cart[CART_SIZE];
static uint8_t other[CART_SIZE];
static uint8_t bios[16384];

static muhtari_media media_for(const void *image, size_t n)
{
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.image = image;
    media.image_size = n;
    return media;
}

/* Loads the cartridge running program into m. */
static void load_program(muhtari *m, const uint8_t *program, size_t n)
{
    make_cart(cart, program, n, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
}

/* Real timer -> effective header wiring -> handler -> public frame.
   Altirra manual chapters 3.4 and 5.7; cartridge notes section 1. */
static void test_cart_irq(void)
{
    static const uint8_t base_program[] = {
        0x78,                      /* SEI */
        0xA9, 7,    0x85, 1,       /* lock 7800 */
        0xA9, 64,   0x8D, 0x58, 4, /* AUDCTL: fast timer1 */
        0xA9, 20,   0x8D, 0x50, 4, /* AUDF1 */
        0xA9, 0xAF, 0x8D, 0x51, 4, /* audible square */
        0xA9, 1,    0x8D, 0x5E, 4, /* IRQEN */
        0x8D, 0x59, 4,             /* STIMER */
        0x58, 0xEA,                /* CLI; NOP */
        0x4C, 0x1E, 0xF0           /* JMP self */
    };
    static const uint8_t base_handler[] = {
        0xEE, 0, 0x18,          /* INC $1800 */
        0xA9, 0, 0x8D, 0x5E, 4, /* acknowledge */
        0x40                    /* RTI */
    };
    for (unsigned layout = 0u; layout < 4u; layout++)
        for (unsigned source = 0u; source < 3u; source++)
            for (unsigned mode = 0; mode < 4u; mode++) {
                unsigned chip = layout == 1u || layout == 3u;
                uint8_t program[sizeof base_program], handler[sizeof base_handler];
                memcpy(program, base_program, sizeof program);
                memcpy(handler, base_handler, sizeof handler);
                program[6] = 0x60u;
                program[21] = (uint8_t)(1u << source);
                if (chip != 0u) {
                    static const unsigned operands[] = {8u, 13u, 18u, 23u, 26u};
                    for (unsigned i = 0u; i < 5u; i++)
                        program[operands[i]] = (uint8_t)(program[operands[i]] - 16u);
                    handler[6] = (uint8_t)(handler[6] - 16u);
                }
                muhtari *m = make();
                make_cart(cart, program, sizeof program, 0u);
                cart[0] = mode == 2u ? 3u : 4u;
                cart[53] = chip != 0u ? 4u : 0u;
                cart[54] = chip != 0u ? 0u : 0x40u; /* legacy fallback at the selected chip */
                cart[67] = layout >= 2u ? 3u : chip != 0u ? 1u : 2u;
                cart[69] = mode == 1u ? 0u : (uint8_t)(1u << chip);
                cart[65] = mode == 3u ? 0xFFu : 0u; /* ignored v4 */
                memcpy(cart + IMAGES_HEADER + 0x100u, handler, sizeof handler);
                cart[CART_SIZE - 2u] = 0u;
                cart[CART_SIZE - 1u] = 0xF1u;
                muhtari_media media = media_for(cart, sizeof cart);
                CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
                m->cpu.s = 0xFDu; /* controlled stack for documentary pushes */
                m->ram[0] = 0u;
                /* Stop exactly after entry to inspect hardware pushes. */
                for (unsigned step = 0; step < 200u && m->cpu.pc != 0xF100u; step++)
                    muhtari__cpu_step(m);
                CHECK_EQ_U64(m->cpu.pc == 0xF100u, mode == 0u);
                if (mode == 0u) {
                    CHECK_EQ_U64(m->cpu.s, 0xFAu);
                    CHECK_EQ_U64(muhtari__bus_peek(m, 0x1FDu), 0xF0u);
                    CHECK_EQ_U64(muhtari__bus_peek(m, 0x1FCu), 0x1Eu);
                    CHECK_EQ_U64(muhtari__bus_peek(m, 0x1FBu) & 0x34u, 0x20u);
                }
                muhtari_frame io;
                frame_io(&io, video, WIDTH, audio, AUDIO_CAP);
                CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(io.audio_count, 54u);
                CHECK_EQ_U64(muhtari__bus_peek(m, 0x1800u), mode == 0u ? 1u : 0u);
                int nonzero = 0;
                for (uint32_t i = 0; i < io.audio_count; i++)
                    nonzero |= audio[i] != 0;
                CHECK(nonzero);
                CHECK(m->bus.ticks - m->frame_start <= MUHTARI__SYNTH_OVERSHOOT_TICKS);
                muhtari_destroy(m);
            }
}

/* A declared cartridge, executed by SALLY, must reach the public PCM.
   POKEY registers/windows: cartridge notes section 2.1 and pokey.md. */
static void test_cart_audio(void)
{
    static const uint16_t types[] = {0x0001u, 0x8000u, 0x0400u, 0x0040u};
    static const uint16_t windows[] = {0x4000u, 0x0800u, 0x0440u, 0x0450u};
    for (unsigned k = 0u; k < 4u; k++) {
        uint16_t at = windows[k];
        uint8_t program[] = {0xA9,
                             7,
                             0x85,
                             1, /* lock 7800 */
                             0xA9,
                             3,
                             0x8D,
                             (uint8_t)(at + 15u),
                             (uint8_t)(at >> 8),
                             0xA9,
                             20,
                             0x8D,
                             (uint8_t)at,
                             (uint8_t)(at >> 8),
                             0xA9,
                             0xAF,
                             0x8D,
                             (uint8_t)(at + 1u),
                             (uint8_t)(at >> 8),
                             0xAD,
                             (uint8_t)(at + 14u),
                             (uint8_t)(at >> 8),
                             0x8D,
                             0,
                             0x18,
                             0x4C,
                             0x13,
                             0xF0};
        muhtari *m = make();
        make_cart(cart, program, sizeof program, 0u);
        cart[53] = (uint8_t)(types[k] >> 8);
        cart[54] = (uint8_t)types[k];
        muhtari_media media = media_for(cart, sizeof cart);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        int nonzero = 0;
        for (unsigned f = 0u; f < 3u; f++) {
            muhtari_frame io;
            frame_io(&io, NULL, 0u, audio, AUDIO_CAP);
            CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
            for (unsigned i = 0u; i < io.audio_count; i++)
                nonzero |= audio[i] != 0;
        }
        CHECK(nonzero);
        CHECK_EQ_HEX(m->ram[0], 255u);
        uint16_t mirror = k == 0u ? 0x7FFEu : k == 1u ? 0x0FFEu : (uint16_t)(at + 14u);
        CHECK_EQ_HEX(muhtari__bus_read(m, mirror), 255u);
        muhtari__bus_write(m, (uint16_t)(mirror - 13u), 0x1Fu);
        CHECK_EQ_U64(m->synth.raw[k == 2u ? 6u : 2u], 206u);
        CHECK_EQ_U64(m->synth.raw[k == 2u ? 2u : 6u], 0u);
        struct muhtari__pokey before[2];
        memcpy(before, m->pokey, sizeof before);
        (void)muhtari__bus_peek(m, (uint16_t)(at + 10u));
        (void)muhtari__cart_read(m, (uint16_t)(at + 10u), 1);
        CHECK(memcmp(before, m->pokey, sizeof before) == 0);
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(m->synth.pokeys, 1u);
        muhtari_destroy(m);
    }
    /* Readable ROM overlaps a write-only POKEY; DMA/peek remain pure. */
    static uint8_t overlap[IMAGES_HEADER + 49152u];
    images_header(overlap, 3u, "Overlap", 49152u, 1u);
    memset(overlap + IMAGES_HEADER, 0x5Au, 49152u);
    overlap[IMAGES_HEADER + 49148u] = 0u;
    overlap[IMAGES_HEADER + 49149u] = 0xF0u;
    muhtari *m = make();
    muhtari_media media = media_for(overlap, sizeof overlap);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    muhtari__bus_write(m, 0x4001u, 0x1Fu);
    CHECK_EQ_U64(m->synth.raw[2], 206u);
    CHECK_EQ_HEX(muhtari__bus_read(m, 0x400Eu), 0x5Au);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x400Eu), 0x5Au);
    CHECK_EQ_HEX(muhtari__cart_read(m, 0x400Eu, 1), 0x5Au);
    /* v4 permits explicit RAM beside POKEY: writes select the chip,
       reads select RAM. v3's conflicting RAM/POKEY pair drops POKEY. */
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    cart[0] = 4u;
    cart[65] = 1u;
    cart[67] = 5u;
    cart[69] = 3u;
    media = media_for(cart, sizeof cart);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 3u);
    m->cart.ram[1] = 0x63u;
    muhtari__bus_write(m, 0x4001u, 0x1Fu);
    CHECK_EQ_U64(m->synth.raw[2], 206u);
    CHECK_EQ_HEX(muhtari__bus_read(m, 0x4001u), 0x63u);
    cart[64] = 99u; /* ignored v4 retains raw fields, never wiring */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.info.a78_irq, 3u);
    CHECK_EQ_U64(m->cart.irq_mask, 0u);
    CHECK_EQ_U64(m->synth.pokeys, 0u);
    cart[64] = 0u;
    cart[65] = 0u;
    cart[67] = 1u; /* lone440 retains secondary wiring and source */
    cart[69] = 2u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 2u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    muhtari__bus_write(m, 0x0441u, 0x1Fu);
    CHECK_EQ_U64(m->synth.raw[6], 206u);
    cart[67] = 3u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->synth.pokeys, 2u);
    muhtari__bus_write(m, 0x0451u, 0x1Fu);
    muhtari__bus_write(m, 0x0443u, 0x18u);
    CHECK_EQ_U64(m->synth.raw[2], 206u);
    CHECK_EQ_U64(m->synth.raw[7], 112u);
    CHECK_EQ_U64(m->synth.raw[6], 0u);
    CHECK_EQ_HEX(muhtari__bus_read(m, 0x045Eu), 255u);
    CHECK_EQ_HEX(muhtari__bus_read(m, 0x044Eu), 255u);
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 0u);
    CHECK_EQ_U64(m->synth.pokeys, 0u);
    muhtari_destroy(m);
}

static const uint8_t tone[] = {
    0xA9, 0x07, 0x85, 0x01, /* lock the 7800 decode */
    0xA9, 0x04, 0x85, 0x15, /* AUDC0 div2 */
    0xA9, 0x05, 0x85, 0x17, /* AUDF0 */
    0xA9, 0x0F, 0x85, 0x19, /* AUDV0 */
    0x4C, 0x10, 0xF0        /* JMP $F010 */
};

static void load_audio_program(muhtari *m)
{
    load_program(m, tone, sizeof tone);
}

/* Validate with audible chip/filter history, pending input and future carry.
   A byte comparison includes every unobserved audio field as well. */
static void test_audio_validate(void)
{
    muhtari *m = make();
    load_audio_program(m);
    run(m, NULL);
    CHECK(m->synth.pre_clip_peak > 0u);
    muhtari_input in;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    in.switches = MUHTARI_SWITCH_RESET;
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_OK);
    muhtari *before = malloc(sizeof *before);
    CHECK(before != NULL);
    if (before == NULL) {
        muhtari_destroy(m);
        return;
    }
    memcpy(before, m, sizeof *before);
    const uint32_t count = (m->audio_rem + TICKS_PER_FRAME * 88u) / 13125u;
    for (unsigned bad = 0u; bad < 8u; bad++) {
        muhtari_frame io;
        frame_io(&io, video, WIDTH, audio, count);
        io.audio_count = COUNT_SENTINEL;
        memset(video, PAD_BYTE, sizeof video);
        for (unsigned i = 0u; i <= AUDIO_CAP; i++) {
            audio[i] = AUDIO_SENTINEL;
        }
        muhtari_status want = MUHTARI_STATUS_ERR_ARGUMENT;
        if (bad == 0u) {
            CHECK_EQ_U64(muhtari_run_frame(m, NULL), want);
        } else {
            if (bad == 1u) {
                io.size = 4u;
                want = MUHTARI_STATUS_ERR_STRUCT_SIZE;
            } else if (bad == 2u) {
                io.size = UINT32_MAX;
                want = MUHTARI_STATUS_ERR_STRUCT_SIZE;
            } else if (bad == 3u || bad == 4u) {
                io.video_pitch = bad == 3u ? WIDTH - 1u : 65537u;
            } else if (bad == 5u || bad == 6u) {
                io.audio_capacity = bad == 5u ? 0u : count - 1u;
                want = MUHTARI_STATUS_ERR_BUFFER_TOO_SMALL;
            }
            CHECK_EQ_U64(muhtari_run_frame(bad == 7u ? NULL : m, &io), want);
            CHECK_EQ_U64(io.audio_count, bad == 1u || bad == 2u || bad == 7u ? COUNT_SENTINEL : 0u);
        }
        CHECK(memcmp(m, before, sizeof *before) == 0);
        for (unsigned i = 0u; i <= AUDIO_CAP; i++) {
            CHECK_EQ_U64(audio[i], AUDIO_SENTINEL);
        }
        for (unsigned i = 0u; i < sizeof video; i++) {
            CHECK_EQ_U64(video[i], PAD_BYTE);
        }
    }
    muhtari_frame io;
    frame_io(&io, NULL, 0u, audio, count);
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(io.audio_count, count);
    CHECK_EQ_U64(audio[count], AUDIO_SENTINEL);
    CHECK(m->bus.ticks > before->bus.ticks);
    free(before);
    muhtari_destroy(m);
}

/* A refused load, for each reason, leaves the previous cartridge running:
   the instance that saw the refusals gives the frames and RAM of one that
   did not. */
static void hsc_tracer(void)
{
    static const uint8_t program[] = {
        0xAD, 0x01, 0x10, /* LDA $1001: restored byte */
        0x8D, 0x02, 0x10, /* STA $1002: changed store */
        0x8D, 0x02, 0x10, /* STA $1002: same-value store */
        0xAD, 0x02, 0x10, /* LDA $1002 */
        0x8D, 0x00, 0x18, /* STA $1800 */
        0x4C, 0x0F, 0xF0  /* JMP $F00F */
    };
    make_cart(cart, program, sizeof program, 0u);
    cart[58] = 1u;
    muhtari *m = make();
    muhtari_media media = media_for(cart, sizeof cart);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cpu.pc, 0xF000u);
    CHECK_EQ_U64(m->frames, 0u);
    CHECK_EQ_U64(m->bus.phi2, 0u);
    muhtari_battery_info battery;
    memset(&battery, 0, sizeof battery);
    battery.size = (uint32_t)sizeof battery;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
    CHECK(battery.data != NULL);
    CHECK_EQ_U64(battery.bytes, 2048u);
    CHECK_EQ_U64(battery.generation, 0u);
    if (battery.data == NULL) {
        muhtari_destroy(m);
        return;
    }
    for (size_t i = 0; i < battery.bytes; i++) {
        CHECK_EQ_HEX(battery.data[i], 0xFFu);
    }
    battery.data[1] = 0x5Au;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery.generation, 0u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x3900u), 0xC6u);
    CHECK_EQ_HEX(muhtari__bus_read(m, 0x3904u), 0xFEu);
    run(m, NULL);
    CHECK_EQ_HEX(m->ram[0], 0x5Au);
    CHECK_EQ_HEX(battery.data[2], 0x5Au);
    uint8_t *pointer = battery.data;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
    CHECK(battery.data == pointer);
    CHECK_EQ_U64(battery.generation, 1u);
    uint64_t ticks = m->bus.ticks;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->bus.ticks, ticks);
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
    CHECK(battery.data == pointer);
    CHECK_EQ_U64(battery.generation, 1u);
    CHECK_EQ_HEX(battery.data[1], 0x5Au);
    CHECK_EQ_HEX(battery.data[2], 0x5Au);
    muhtari_destroy(m);
}

static muhtari_battery_info battery_of(const muhtari *m)
{
    muhtari_battery_info b;
    memset(&b, 0, sizeof b);
    b.size = (uint32_t)sizeof b;
    CHECK_EQ_U64(muhtari_get_battery(m, &b), MUHTARI_STATUS_OK);
    return b;
}

static void xm_hsc_lifecycle(void)
{
    static uint8_t image[128u + 4096u], saved[34816u], firmware[4096u], installed[4096u];
    static muhtari snapshot;
    static const uint8_t program[] = {0xA9, 8,    0x8D, 0x70, 4,    0xAD, 0,
                                      0x10, 0x8D, 0,    0x18, 0x4C, 0x0B, 0xF0};
    for (unsigned region = MUHTARI_REGION_NTSC; region <= MUHTARI_REGION_PAL; region++) {
        for (unsigned supplied = 0u; supplied < 2u; supplied++) {
            alloc_counts counts;
            muhtari_config cfg = alloc_config(&counts);
            muhtari *m = NULL;
            CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
            size_t n = images_linear(image, 4u, 4096u);
            memcpy(image + 128u, program, sizeof program);
            image[n - 4u] = 0u;
            image[n - 3u] = 0xF0u;
            memset(firmware, 0xA6, sizeof firmware);
            firmware[0x900u] = 0xC6u;
            firmware[0x904u] = 0xFEu;
            muhtari_media media = media_for(image, n);
            media.expansion = MUHTARI_EXPANSION_XM;
            media.region = region;
            media.port[1] = MUHTARI_PORT_SAVEKEY;
            if (supplied != 0u) {
                media.hsc_rom = firmware;
                media.hsc_rom_size = sizeof firmware;
            }
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            muhtari_battery_info before = battery_of(m);
            CHECK_EQ_U64(before.hsc_attached, 1u);
            CHECK_EQ_U64(before.bytes, sizeof saved);
            CHECK_EQ_U64(before.layout_version, 1u);
            CHECK_EQ_U64(before.eeprom_port, 2u);
            muhtari_const_span rom = {0};
            rom.size = (uint32_t)sizeof rom;
            CHECK_EQ_U64(muhtari_get_hsc_rom(m, &rom), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(rom.bytes, 4096u);
            memcpy(installed, rom.data, sizeof installed);
            /* Import before any execution, while both decode windows are hidden. */
            memset(saved, 0x69, sizeof saved);
            saved[0] = 0x5Au;
            saved[2047u] = 0xB7u;
            memcpy(before.data, saved, sizeof saved);
            m->bus.open_bus = 0x67u;
            const uint16_t endpoints[] = {0x1000u, 0x17FFu, 0x3000u, 0x3FFFu};
            for (unsigned i = 0u; i < 4u; i++)
                CHECK_EQ_U64(muhtari__bus_peek(m, endpoints[i]), 0x67u);
            muhtari__bus_write(m, 0x1000u, 0xEEu);
            muhtari__bus_write(m, 0x17FFu, 0xEEu);
            CHECK(memcmp(before.data, saved, sizeof saved) == 0);
            CHECK_EQ_U64(battery_of(m).generation, 0u);
            run(m, NULL);
            CHECK_EQ_U64(m->ram[0], 0x5Au);
            CHECK_EQ_U64(muhtari__bus_peek(m, 0x17FFu), 0xB7u);
            CHECK_EQ_U64(muhtari__bus_peek(m, 0x3000u), supplied != 0u ? 0xA6u : 0xFFu);
            CHECK_EQ_U64(muhtari__bus_peek(m, 0x3FFFu), supplied != 0u ? 0xA6u : 0xFFu);
            CHECK_EQ_U64(muhtari__bus_peek(m, 0x3900u), 0xC6u);
            muhtari__bus_write(m, 0x1000u, 0x5Au);
            CHECK_EQ_U64(battery_of(m).generation, 0u);
            muhtari__bus_write(m, 0x17FFu, 0x81u);
            saved[2047u] = 0x81u;
            for (unsigned gate = 0u; gate < 4u; gate++) {
                uint8_t control = gate < 2u ? 0u : 8u;
                muhtari__bus_write(m, 0x0470u, control);
                if (control == 0u)
                    muhtari__bus_write(m, 0x17FFu, 0xEEu);
                muhtari_battery_info after = battery_of(m);
                CHECK(after.data == before.data);
                CHECK_EQ_U64(after.bytes, before.bytes);
                CHECK_EQ_U64(after.layout_version, before.layout_version);
                CHECK_EQ_U64(after.hsc_attached, before.hsc_attached);
                CHECK_EQ_U64(after.firmware_flags, before.firmware_flags);
                CHECK(memcmp(after.hsc_sha1, before.hsc_sha1, 20u) == 0);
                CHECK_EQ_U64(after.generation, 1u);
                CHECK(memcmp(after.data, saved, sizeof saved) == 0);
                muhtari_const_span current = {0};
                current.size = (uint32_t)sizeof current;
                CHECK_EQ_U64(muhtari_get_hsc_rom(m, &current), MUHTARI_STATUS_OK);
                CHECK(current.data == rom.data);
                CHECK_EQ_U64(current.bytes, rom.bytes);
                CHECK(memcmp(current.data, installed, sizeof installed) == 0);
            }
            muhtari_input input = {0};
            input.size = (uint32_t)sizeof input;
            input.switches = MUHTARI_SWITCH_RESET;
            CHECK_EQ_U64(muhtari_set_input(m, &input), MUHTARI_STATUS_OK);
            run(m, NULL);
            CHECK_EQ_U64(m->cart.expansion.control, 8u);
            uint8_t *physical = m->cart.expansion.ram;
            physical[131071u] = 0x7Bu;
            muhtari__bus_write(m, 0x0478u, 0xFEu);
            muhtari__bus_write(m, 0x047Cu, 0xDCu);
            uint32_t calls = counts.allocs;
            CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
            CHECK(m->cart.expansion.ram == physical);
            CHECK_EQ_U64(m->cart.expansion.kind, MUHTARI_EXPANSION_XM);
            CHECK_EQ_U64(m->cart.expansion.control, 0u);
            CHECK_EQ_U64(m->cart.expansion.cpu_pages, 0u);
            CHECK_EQ_U64(m->cart.expansion.maria_pages, 0u);
            CHECK_EQ_U64(physical[131071u], 0u);
            CHECK_EQ_U64(battery_of(m).generation, 1u);
            muhtari_battery_info retained = battery_of(m);
            CHECK(retained.data == before.data);
            CHECK_EQ_U64(retained.bytes, before.bytes);
            CHECK_EQ_U64(retained.layout_version, before.layout_version);
            CHECK_EQ_U64(retained.hsc_attached, before.hsc_attached);
            CHECK_EQ_U64(retained.firmware_flags, before.firmware_flags);
            CHECK(memcmp(retained.hsc_sha1, before.hsc_sha1, 20u) == 0);
            CHECK(memcmp(rom.data, installed, sizeof installed) == 0);
            CHECK(memcmp(before.data, saved, sizeof saved) == 0);
            CHECK_EQ_U64(counts.allocs, calls);
            memcpy(&snapshot, m, sizeof snapshot);
            media.hsc_mode = MUHTARI_HSC_OFF;
            media.hsc_rom = firmware;
            media.hsc_rom_size = sizeof firmware;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_HSC);
            media.hsc_mode = MUHTARI_HSC_AUTO;
            media.hsc_rom_size = 4095u;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_HSC);
            CHECK_EQ_U64(counts.allocs, calls);
            CHECK(memcmp(&snapshot, m, sizeof snapshot) == 0);
            media.hsc_mode = MUHTARI_HSC_OFF;
            media.hsc_rom = NULL;
            media.hsc_rom_size = 0u;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(battery_of(m).hsc_attached, 0u);
            CHECK_EQ_U64(battery_of(m).bytes, 32768u);
            muhtari__bus_write(m, 0x0470u, 8u);
            m->bus.open_bus = 0x67u;
            CHECK_EQ_U64(muhtari__bus_peek(m, 0x3900u), 0x67u);
            muhtari_destroy(m);
            CHECK_EQ_U64(counts.allocs, counts.frees);
        }
    }
}

static void test_hsc_decode(void)
{
    xm_hsc_lifecycle();
    muhtari *m = make();
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    muhtari_battery_info b = battery_of(m);
    CHECK(b.data == NULL);
    CHECK_EQ_U64(b.bytes, 0);
    m->bus.open_bus = 0x67u;
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x1000u), 0x67);
    CHECK_EQ_HEX(muhtari__peek(m, 0x3000u), 0x67);
    media.hsc_mode = MUHTARI_HSC_ON;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    b = battery_of(m);
    for (uint32_t i = 0; i < 2048u; i++) {
        uint16_t addr = (uint16_t)(0x1000u + i);
        uint8_t v = (uint8_t)(i * 17u + 3u);
        muhtari__bus_write(m, addr, v);
        CHECK_EQ_HEX(b.data[i], v);
        CHECK_EQ_HEX(muhtari__bus_read(m, addr), v);
        CHECK_EQ_HEX(muhtari__peek(m, addr), v);
        CHECK_EQ_HEX(muhtari__bus_peek(m, addr), v);
        CHECK_EQ_HEX(muhtari__cart_read(m, addr, 1), v);
    }
    uint64_t changed = battery_of(m).generation;
    for (uint32_t i = 0; i < 4096u; i++) {
        uint16_t addr = (uint16_t)(0x3000u + i);
        uint8_t want = i == 0x900u                              ? 0xC6u
                       : i == 0x904u                            ? 0xFEu
                       : i >= 0xFEBu && (i - 0xFEBu) % 3u == 0u ? 0x60u
                                                                : 0xFFu;
        CHECK_EQ_HEX(muhtari__bus_read(m, addr), want);
        CHECK_EQ_HEX(muhtari__peek(m, addr), want);
        CHECK_EQ_HEX(muhtari__bus_peek(m, addr), want);
        CHECK_EQ_HEX(muhtari__cart_read(m, addr, 1), want);
        muhtari__bus_write(m, addr, 0u);
        CHECK_EQ_HEX(muhtari__bus_peek(m, addr), want);
    }
    CHECK_EQ_U64(battery_of(m).generation, changed);
    m->battery.generation = UINT64_MAX;
    muhtari__bus_write(m, 0x1000u, (uint8_t)(b.data[0] ^ 1u));
    CHECK_EQ_U64(battery_of(m).generation, 0);
    muhtari__bus_write(m, 0x1000u, b.data[0]);
    CHECK_EQ_U64(battery_of(m).generation, 0);
    /* Endpoints stay in their existing owners and MEN still gates both views. */
    m->bus.open_bus = 0x67u;
    CHECK_EQ_HEX(muhtari__peek(m, 0x0FFFu), 0x67);
    CHECK_EQ_HEX(muhtari__peek(m, 0x2FFFu), 0x67);
    CHECK_EQ_HEX(muhtari__peek(m, 0x4000u), 0x67);
    m->ram[0] = 0x81u;
    CHECK_EQ_HEX(muhtari__peek(m, 0x1800u), 0x81);
    m->bus.inptctrl = 0u;
    CHECK_EQ_HEX(muhtari__peek(m, 0x1000u), 0x67);
    CHECK_EQ_HEX(muhtari__peek(m, 0x3900u), 0x67);
    muhtari__bus_write(m, 0x1000u, 0x44u);
    CHECK_EQ_U64(battery_of(m).generation, 0);
    m->bios_size = 4096u;
    memset(m->bios, 0x93, 4096u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x3900u), 0x93);
    m->bus.inptctrl = MUHTARI__INPTCTRL_MEN;
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x3900u), 0xC6);
    /* The $0800 POKEY mirror ends at $0FFF, directly before HSC SRAM. */
    m->bios_size = 0u;
    m->cart.pokey_at[0] = 0x0800u;
    muhtari__bus_write(m, 0x1000u, 0x55u);
    CHECK_EQ_HEX(b.data[0], 0x55);
    muhtari__bus_write(m, 0x0FFFu, 3u);
    CHECK_EQ_HEX(b.data[0], 0x55);
    muhtari_destroy(m);
}

static void test_hsc_firmware(void)
{
    uint8_t firmware[4096];
    for (unsigned i = 0; i < sizeof firmware; i++) {
        firmware[i] = (uint8_t)(i * 13u + 7u);
    }
    firmware[0x900] = 0xC6u;
    firmware[0x904] = 0xFEu;
    /* Independent hashlib SHA-1 of the above arithmetic fixture. */
    static const uint8_t expected[20] = {0xdc, 0xcb, 0x94, 0xa8, 0x31, 0xfc, 0x39,
                                         0x16, 0x36, 0x7f, 0xef, 0xa8, 0xdc, 0x1e,
                                         0x8f, 0x99, 0xe8, 0xe6, 0x2c, 0x1b};
    alloc_counts counts;
    muhtari_config cfg = alloc_config(&counts);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    make_cart(cart, prog_count, sizeof prog_count, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    media.hsc_rom = firmware;
    media.hsc_rom_size = sizeof firmware;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    muhtari_battery_info b = battery_of(m);
    CHECK_EQ_U64(b.hsc_attached, 1);
    CHECK_EQ_U64(b.firmware_flags, MUHTARI_HSC_FIRMWARE_WARN_UNKNOWN);
    CHECK(memcmp(b.hsc_sha1, expected, sizeof expected) == 0);
    muhtari_const_span rom;
    memset(&rom, 0, sizeof rom);
    rom.size = (uint32_t)sizeof rom;
    CHECK_EQ_U64(muhtari_get_hsc_rom(m, &rom), MUHTARI_STATUS_OK);
    CHECK(rom.data != firmware);
    CHECK(memcmp(rom.data, firmware, sizeof firmware) == 0);
    for (unsigned i = 0; i < sizeof firmware; i++) {
        uint16_t addr = (uint16_t)(0x3000u + i);
        CHECK_EQ_HEX(muhtari__bus_read(m, addr), firmware[i]);
        CHECK_EQ_HEX(muhtari__bus_peek(m, addr), firmware[i]);
        CHECK_EQ_HEX(muhtari__peek(m, addr), firmware[i]);
        CHECK_EQ_HEX(muhtari__cart_read(m, addr, 1), firmware[i]);
    }
    b.data[9] = 0x28u;
    muhtari__bus_write(m, 0x100Au, 0x49u);
    run(m, NULL);
    muhtari *control = make();
    CHECK_EQ_U64(muhtari_load(control, &media), MUHTARI_STATUS_OK);
    for (unsigned i = 0; i < sizeof firmware; i++) {
        (void)muhtari__bus_read(control, (uint16_t)(0x3000u + i));
    }
    muhtari__bus_write(control, 0x100Au, 0x49u);
    run(control, NULL);
    uint32_t calls = counts.allocs;
    static const size_t bad_sizes[] = {0u, 4095u, 4097u, 16384u};
    for (unsigned i = 0; i < sizeof bad_sizes / sizeof bad_sizes[0]; i++) {
        media.hsc_rom_size = bad_sizes[i];
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_HSC);
    }
    media.hsc_rom = NULL;
    media.hsc_rom_size = sizeof firmware;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_HSC);
    media.hsc_rom = firmware;
    media.hsc_mode = MUHTARI_HSC_OFF;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_HSC);
    CHECK_EQ_U64(counts.allocs, calls);
    CHECK_EQ_HEX(b.data[9], 0x28);
    CHECK_EQ_U64(battery_of(m).generation, 1);
    CHECK(battery_of(m).data == b.data);
    CHECK(memcmp(m->battery.rom, firmware, sizeof firmware) == 0);
    run(m, video);
    run(control, video2);
    CHECK(memcmp(video, video2, sizeof video) == 0);
    CHECK(memcmp(m->ram, control->ram, sizeof m->ram) == 0);
    media.hsc_mode = MUHTARI_HSC_AUTO;
    counts.fail_from = calls + 1u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_NO_MEMORY);
    CHECK_EQ_HEX(b.data[9], 0x28);
    CHECK_EQ_U64(battery_of(m).generation, 1);
    counts.fail_from = 0u;
    /* Aliasing installed memory is staged before successful replacement. */
    media.hsc_rom = rom.data;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK(memcmp(m->battery.rom, firmware, sizeof firmware) == 0);
    CHECK_EQ_U64(battery_of(m).generation, 0);
    CHECK_EQ_HEX(b.data[9], 0xFF);
    for (unsigned signature = 0; signature < 2u; signature++) {
        firmware[signature == 0u ? 0x900u : 0x904u] = 0u;
        media.hsc_rom = firmware;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(battery_of(m).firmware_flags,
                     MUHTARI_HSC_FIRMWARE_WARN_UNKNOWN | MUHTARI_HSC_FIRMWARE_WARN_SIGNATURE);
    }
    CHECK_EQ_U64(battery_of(control).generation, 1);
    muhtari_destroy(control);
    muhtari_destroy(m);
    CHECK_EQ_U64(counts.frees + 1u, counts.allocs); /* one failed allocation */
}

/* Software that finds the High Score Cartridge's detection bytes calls its
   seven entry points as subroutines, so each must return (cartridge preparation
   section 4.1). The returns are this core's stub, not the cartridge's firmware.
   An erased entry runs on into the next one, so a later return would hide it:
   its FF FF FF is ISC $FFFF,X, which with X at $FF writes $00FE.
   The identity is the one the stub gave before the returns were added, so states
   saved then still load. */
static void test_hsc_stub_entries(void)
{
    uint8_t program[74] = {
        0xA2, 0xFF, 0x9A,                         /* stack at $01FF */
        0xA9, 0x00, 0x8D, 0x00, 0x18,             /* $1800 = 0 */
        0x85, 0xFE,                               /* $FE = 0 */
        0xAD, 0x00, 0x39, 0xC9, 0xC6, 0xD0, 0x36, /* $3900 is $C6 */
        0xAD, 0x04, 0x39, 0xC9, 0xFE, 0xD0, 0x2F  /* $3904 is $FE */
    };
    size_t n = 24u;
    for (unsigned entry = 0x3FEBu; entry <= 0x3FFDu; entry += 3u) {
        const uint8_t call[] = {0x20, (uint8_t)entry, (uint8_t)(entry >> 8), /* JSR */
                                0xEE, 0x00,           0x18};                 /* INC $1800 */
        memcpy(program + n, call, sizeof call);
        n += sizeof call;
    }
    const uint8_t report[] = {0xA5, 0xFE, 0x8D, 0x01, 0x18}; /* $1801 = $FE */
    memcpy(program + n, report, sizeof report);
    n += sizeof report;
    program[n++] = 0x4C; /* JMP self */
    program[n++] = 0x47;
    program[n++] = 0xF0;
    make_cart(cart, program, n, 0u);
    cart[58] = 1u;
    muhtari *m = make();
    muhtari_media media = media_for(cart, sizeof cart);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    static const uint8_t identity[32] = {0xce, 0x3f, 0xaf, 0x5f, 0xd2, 0x8a, 0x8e, 0xc5,
                                         0xeb, 0xbe, 0x7c, 0x83, 0x14, 0xed, 0x93, 0xc8,
                                         0x71, 0xfe, 0x71, 0x1e, 0xe1, 0x63, 0x5b, 0x58,
                                         0x75, 0xfa, 0x3b, 0xf0, 0x73, 0x24, 0x46, 0xa4};
    CHECK(memcmp(m->state_identity, identity, sizeof identity) == 0);
    run(m, NULL);
    CHECK_EQ_U64(m->ram[0], 7u);
    CHECK_EQ_U64(m->ram[1], 0u);
    muhtari_destroy(m);
}

static void test_hsc_topology(void)
{
    muhtari *m = make();
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    for (unsigned h = 0; h < 2u; h++) {
        for (unsigned p = 0; p < 3u; p++) {
            media.hsc_mode = h != 0u ? MUHTARI_HSC_ON : MUHTARI_HSC_OFF;
            media.port[0] = p == 1u ? MUHTARI_PORT_SAVEKEY : 0u;
            media.port[1] = p == 2u ? MUHTARI_PORT_ATARIVOX : 0u;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            muhtari_battery_info b = battery_of(m);
            CHECK_EQ_U64(b.bytes, (h != 0u ? 2048u : 0u) + (p != 0u ? 32768u : 0u));
            CHECK_EQ_U64(b.eeprom_port, p);
            CHECK_EQ_U64(b.hsc_attached, h);
            CHECK_EQ_U64(b.eeprom_device, p == 1u   ? MUHTARI_PORT_SAVEKEY
                                          : p == 2u ? MUHTARI_PORT_ATARIVOX
                                                    : 0u);
        }
    }
    muhtari_battery_info before = battery_of(m);
    before.data[2048] = 0x41u;
    muhtari_input input;
    memset(&input, 0, sizeof input);
    input.size = (uint32_t)sizeof input;
    input.device[0] = MUHTARI_PORT_JOYSTICK;
    input.buttons[0] = MUHTARI_BUTTON_UP;
    CHECK_EQ_U64(muhtari_set_input(m, &input), MUHTARI_STATUS_OK);
    struct muhtari__ports pending = m->ports;
    for (unsigned bad = 0u; bad < 4u; bad++) {
        input.device[0] = bad == 0u ? MUHTARI_PORT_SAVEKEY : MUHTARI_PORT_JOYSTICK;
        input.device[1] = bad == 1u   ? MUHTARI_PORT_UNPLUGGED
                          : bad == 2u ? MUHTARI_PORT_SAVEKEY
                                      : MUHTARI_PORT_PROLINE;
        input.buttons[0] = MUHTARI_BUTTON_DOWN;
        CHECK_EQ_U64(muhtari_set_input(m, &input), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
        CHECK(memcmp(&m->ports, &pending, sizeof pending) == 0);
        CHECK(battery_of(m).data == before.data);
        CHECK_EQ_HEX(before.data[2048], 0x41u);
    }
    input.device[0] = MUHTARI_PORT_JOYSTICK;
    input.device[1] = MUHTARI_PORT_ATARIVOX;
    CHECK_EQ_U64(muhtari_set_input(m, &input), MUHTARI_STATUS_OK);
    media.port[0] = MUHTARI_PORT_SAVEKEY;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    CHECK(battery_of(m).data == before.data);
    CHECK_EQ_HEX(before.data[2048], 0x41);
    media = media_for(cart, sizeof cart);
    cart[55] = MUHTARI_PORT_ATARIVOX;
    cart[56] = MUHTARI_PORT_ATARIVOX;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    media.port[0] = MUHTARI_PORT_UNPLUGGED;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery_of(m).eeprom_port, 2);
    cart[55] = MUHTARI_PORT_PROLINE;
    cart[56] = MUHTARI_PORT_PROLINE;
    cart[58] = 2u; /* save hint defaults to port 2 */
    media.port[0] = 0u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery_of(m).eeprom_port, 2);
    media.port[1] = MUHTARI_PORT_UNPLUGGED;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery_of(m).bytes, 0);
    media.port[1] = MUHTARI_PORT_JOYSTICK;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery_of(m).bytes, 0);
    cart[58] = 1u;
    media.hsc_mode = MUHTARI_HSC_OFF;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(battery_of(m).hsc_attached, 0);
    muhtari_destroy(m);
}

/* Build real CPU pin traffic without a fixture or a direct persistent
   write. Completion tests stop just after STOP; the cartridge then spins
   or jams without touching RIOT (controllers.md, Serial EEPROM). */
static uint8_t battery_program[1024];
static size_t battery_program_bytes;
static uint16_t battery_stop_pc;

static void battery_emit(uint16_t reg, uint8_t value)
{
    const uint8_t code[] = {0xA9u, value, 0x8Du, (uint8_t)reg, (uint8_t)(reg >> 8)};
    CHECK(battery_program_bytes + sizeof code < sizeof battery_program);
    memcpy(battery_program + battery_program_bytes, code, sizeof code);
    battery_program_bytes += sizeof code;
}

static void battery_pin(unsigned p, unsigned scl, unsigned sda)
{
    battery_emit(0x0281u,
                 (uint8_t)(((scl == 0u ? 8u : 0u) | (sda == 0u ? 4u : 0u)) << (p == 0u ? 4u : 0u)));
}

static void battery_byte(unsigned p, uint8_t value)
{
    for (unsigned i = 0u; i < 8u; i++) {
        unsigned bit = (unsigned)(value >> (7u - i)) & 1u;
        battery_pin(p, 0u, bit);
        battery_pin(p, 1u, bit);
        battery_pin(p, 0u, bit);
    }
    battery_pin(p, 0u, 1u);
    battery_pin(p, 1u, 1u);
    battery_pin(p, 0u, 1u);
}

static void battery_load_baseline_region(muhtari *m, uint8_t value, unsigned jam, uint8_t baseline,
                                         uint32_t region, unsigned p)
{
    battery_program_bytes = 0u;
    battery_emit(0x0280u, 0u);
    battery_pin(p, 1u, 1u);
    battery_pin(p, 1u, 0u);
    battery_pin(p, 0u, 0u);
    battery_byte(p, 0xA0u);
    battery_byte(p, 0u);
    battery_byte(p, 3u);
    battery_byte(p, value);
    battery_pin(p, 0u, 0u);
    battery_pin(p, 1u, 0u);
    battery_pin(p, 1u, 1u);
    battery_stop_pc = (uint16_t)(0xF000u + battery_program_bytes);
    battery_program[battery_program_bytes++] = jam != 0u ? 0x02u : 0x4Cu;
    battery_program[battery_program_bytes++] = (uint8_t)battery_stop_pc;
    battery_program[battery_program_bytes++] = (uint8_t)(battery_stop_pc >> 8);
    make_cart(cart, battery_program, battery_program_bytes, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    media.hsc_mode = MUHTARI_HSC_ON;
    media.region = region;
    media.port[p] = MUHTARI_PORT_SAVEKEY;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    battery_of(m).data[2051] = baseline;
    for (unsigned steps = 0u; steps < 1000u && m->cpu.pc != battery_stop_pc; steps++) {
        muhtari__cpu_step(m);
    }
    CHECK_EQ_HEX(m->cpu.pc, battery_stop_pc);
    CHECK_EQ_U64(m->savekey.pending, 1u);
    CHECK_EQ_HEX(m->battery.data[2051], baseline);
    CHECK_EQ_U64(m->battery.generation, 0u);
}

static void battery_no_poll_region(uint32_t region, unsigned p)
{
    for (unsigned mode = 0u; mode < 4u; mode++) {
        muhtari *m = make();
        battery_load_baseline_region(m, 0x5Au, mode == 1u ? 1u : 0u, 0xFFu, region, p);
        if (mode == 2u) {
            /* A real WSYNC hold, then MARIA's per-line DMA setup. */
            muhtari__bus_write(m, 0x0024u, 0u);
            m->maria.reg[0x1Cu] = 0x40u;
            m->maria.reg[0x0Cu] = 0x18u;
            m->maria.reg[0x10u] = 0x80u;
            for (unsigned zone = 0u; zone < 16u; zone++) {
                m->ram[0x80u + 3u * zone] = 15u;
                m->ram[0x81u + 3u * zone] = 0x19u;
                m->ram[0x82u + 3u * zone] = 0u;
            }
        } else if (mode == 3u) {
            /* The page becomes due beyond the logical frame horizon but
               inside the instruction the CPU must finish. */
            m->savekey.busy_until = m->frame_deadline + 1u;
        }
        uint64_t due = m->savekey.busy_until;
        muhtari_frame invalid;
        frame_io(&invalid, video, WIDTH - 1u, NULL, 0u);
        muhtari *unchanged = malloc(sizeof *unchanged);
        CHECK(unchanged != NULL);
        if (unchanged == NULL) {
            muhtari_destroy(m);
            return;
        }
        memcpy(unchanged, m, sizeof *unchanged);
        struct muhtari__savekey saved = m->savekey;
        uint64_t tick = m->bus.ticks;
        CHECK_EQ_U64(muhtari_run_frame(m, &invalid), MUHTARI_STATUS_ERR_ARGUMENT);
        CHECK(memcmp(&saved, &m->savekey, sizeof saved) == 0);
        CHECK_EQ_U64(m->bus.ticks, tick);
        CHECK(memcmp(unchanged, m, sizeof *m) == 0);
        free(unchanged);
        run(m, NULL);
        if (mode != 3u && m->bus.ticks < due) {
            CHECK_EQ_HEX(battery_of(m).data[2051], 0xFFu);
            run(m, NULL);
        }
        CHECK(m->bus.ticks >= due);
        CHECK_EQ_HEX(battery_of(m).data[2051], 0x5Au);
        CHECK_EQ_U64(battery_of(m).generation, 1u);
        CHECK_EQ_U64(m->savekey.pending, 0u);
        if (mode == 2u) {
            unsigned dma_cost = 0u;
            for (unsigned line = 0u; line < muhtari__timing(m).lines; line++) {
                dma_cost += m->maria.stats[line].cost;
            }
            CHECK(dma_cost != 0u);
        }
        muhtari_destroy(m);
    }
    /* Resume a synthetic BIOS at a real lock-to-2600 write. Its partial
       execution makes a page due even though the frame is refused. */
    muhtari *m = make();
    battery_load_baseline_region(m, 0x5Au, 0u, 0xFFu, region, p);
    const uint8_t reject[] = {0xA9u, 0x01u, 0x85u, 0x01u};
    m->bios_size = 4096u;
    memcpy(m->bios + (m->cpu.pc & 0x0FFFu), reject, sizeof reject);
    m->boot.handoff_frame = 0u;
    m->bus.inptctrl = 0u;
    m->bus.halt_gate_writes = 0u;
    m->savekey.busy_until = m->bus.ticks + 1u;
    muhtari_frame io;
    frame_io(&io, NULL, 0u, NULL, 0u);
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_BIOS_REJECTED_CART);
    CHECK_EQ_HEX(battery_of(m).data[2051], 0x5Au);
    CHECK_EQ_U64(battery_of(m).generation, 1u);
    uint64_t tick = m->bus.ticks;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_ERR_BIOS_REJECTED_CART);
    CHECK_EQ_U64(m->bus.ticks, tick);
    CHECK_EQ_U64(battery_of(m).generation, 1u);
    muhtari_destroy(m);
}

static void battery_deadline_region(uint32_t region, unsigned p)
{
    for (unsigned edge = 0u; edge < 3u; edge++) {
        muhtari *m = make();
        battery_load_baseline_region(m, 0x6Bu, 0u, 0xFFu, region, p);
        uint64_t due = m->savekey.busy_until;
        muhtari__savekey_catch_up(m, due - 1u + edge);
        CHECK_EQ_HEX(battery_of(m).data[2051], edge == 0u ? 0xFFu : 0x6Bu);
        CHECK_EQ_U64(battery_of(m).generation, edge == 0u ? 0u : 1u);
        muhtari_destroy(m);
    }
    /* A real unchanged ORA access observes completion at its slow data
       tick, rather than its start or end. */
    for (unsigned edge = 0u; edge < 3u; edge++) {
        muhtari *m = make();
        battery_load_baseline_region(m, 0x6Bu, 0u, 0xFFu, region, p);
        m->savekey.busy_until = m->bus.ticks + 6u - edge;
        muhtari__bus_write(m, 0x0280u, m->riot.ora);
        CHECK_EQ_HEX(battery_of(m).data[2051], edge == 0u ? 0xFFu : 0x6Bu);
        CHECK_EQ_U64(battery_of(m).generation, edge == 0u ? 0u : 1u);
        muhtari_destroy(m);
    }
    for (unsigned same = 0u; same < 2u; same++) {
        muhtari *m = make();
        battery_load_baseline_region(m, 0x5Au, 0u, same != 0u ? 0x5Au : 0xFFu, region, p);
        m->battery.generation = UINT64_MAX;
        muhtari__savekey_catch_up(m, m->savekey.busy_until - 1u);
        CHECK_EQ_U64(m->savekey.pending, 1u); /* same-value programming is busy */
        CHECK_EQ_U64(battery_of(m).generation, UINT64_MAX);
        muhtari__savekey_catch_up(m, m->savekey.busy_until);
        CHECK_EQ_U64(m->savekey.pending, 0u);
        CHECK_EQ_U64(battery_of(m).generation, same != 0u ? UINT64_MAX : 0u);
        muhtari_destroy(m);
    }
}

static void battery_reset_region(uint32_t region, unsigned p)
{
    for (unsigned edge = 0u; edge < 3u; edge++) {
        muhtari *m = make();
        battery_load_baseline_region(m, 0x73u, 0u, 0xFFu, region, p);
        muhtari_battery_info original = battery_of(m);
        uint8_t *pointer = original.data;
        m->bus.ticks = m->savekey.busy_until - 1u + edge;
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(m->effective_region, region);
        muhtari_battery_info retained = battery_of(m);
        original.generation = edge == 0u ? 0u : 1u;
        CHECK(memcmp(&original, &retained, sizeof original) == 0);
        CHECK(battery_of(m).data == pointer);
        CHECK_EQ_HEX(pointer[2051], edge == 0u ? 0xFFu : 0x73u);
        CHECK_EQ_U64(battery_of(m).generation, edge == 0u ? 0u : 1u);
        CHECK_EQ_U64(m->savekey.pending, 0u);
        CHECK_EQ_U64(m->savekey.sda_low, 0u);
        for (size_t at = 0u; at < retained.bytes; at++)
            CHECK_EQ_HEX(pointer[at], at == 2051u && edge != 0u ? 0x73u : 0xFFu);
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        CHECK_EQ_HEX(pointer[2051], edge == 0u ? 0xFFu : 0x73u);
        CHECK_EQ_U64(battery_of(m).generation, edge == 0u ? 0u : 1u);
        muhtari_destroy(m);
    }
    muhtari *m = make();
    battery_load_baseline_region(m, 0x73u, 0u, 0xFFu, region, p);
    struct muhtari__savekey protocol = m->savekey;
    uint16_t pc = m->cpu.pc;
    muhtari_battery_info before = battery_of(m);
    muhtari_media media = media_for(cart, sizeof cart);
    media.port[0] = MUHTARI_PORT_SAVEKEY;
    media.port[1] = MUHTARI_PORT_ATARIVOX;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    CHECK(memcmp(&protocol, &m->savekey, sizeof protocol) == 0);
    CHECK_EQ_HEX(m->cpu.pc, pc);
    CHECK(battery_of(m).data == before.data);
    run(m, NULL);
    run(m, NULL);
    CHECK_EQ_HEX(before.data[2051], 0x73u);
    CHECK_EQ_U64(battery_of(m).generation, 1u);
    /* An already-due old page must never publish into a newly loaded
       baseline, even when its new topology is the same. */
    battery_load_baseline_region(m, 0x73u, 0u, 0xFFu, region, p);
    m->bus.ticks = m->savekey.busy_until;
    media.region = region == MUHTARI_REGION_PAL ? MUHTARI_REGION_NTSC : MUHTARI_REGION_PAL;
    media.port[0] = 0u;
    media.port[1] = 0u;
    media.port[p] = MUHTARI_PORT_SAVEKEY;
    media.hsc_mode = MUHTARI_HSC_ON;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(battery_of(m).data[2051], 0xFFu);
    CHECK_EQ_U64(battery_of(m).generation, 0u);
    CHECK_EQ_U64(m->savekey.pending, 0u);
    muhtari_destroy(m);
}

static void test_battery_no_poll(void)
{
    for (unsigned p = 0u; p < 2u; p++) {
        battery_no_poll_region(MUHTARI_REGION_NTSC, p);
        battery_no_poll_region(MUHTARI_REGION_PAL, p);
    }
}

static void test_battery_deadline(void)
{
    for (unsigned p = 0u; p < 2u; p++) {
        battery_deadline_region(MUHTARI_REGION_NTSC, p);
        battery_deadline_region(MUHTARI_REGION_PAL, p);
    }
}

static void test_battery_reset(void)
{
    for (unsigned p = 0u; p < 2u; p++) {
        battery_reset_region(MUHTARI_REGION_NTSC, p);
        battery_reset_region(MUHTARI_REGION_PAL, p);
    }
}

static void battery_allocation_region(uint32_t region)
{
    static uint8_t firmware[4096];
    memset(firmware, 0xFF, sizeof firmware);
    firmware[0x900] = 0xC6u;
    firmware[0x904] = 0xFEu;
    for (unsigned layout = 0u; layout < 4u; layout++) {
        alloc_counts counts;
        muhtari_config cfg = alloc_config(&counts);
        muhtari *m = NULL;
        CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
        make_cart(cart, prog_idle, sizeof prog_idle, 0u);
        muhtari_media media = media_for(cart, sizeof cart);
        media.region = region;
        media.hsc_mode = (layout & 1u) != 0u ? MUHTARI_HSC_ON : MUHTARI_HSC_OFF;
        if ((layout & 2u) != 0u)
            media.port[layout == 2u ? 0u : 1u] = MUHTARI_PORT_SAVEKEY;
        if ((layout & 1u) != 0u) {
            media.hsc_rom = firmware;
            media.hsc_rom_size = sizeof firmware;
        }
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        muhtari_battery_info before = battery_of(m);
        uint32_t calls = counts.allocs;
        for (unsigned frame = 0u; frame < 3u; frame++) {
            run(m, NULL);
            CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
            CHECK(battery_of(m).data == before.data);
        }
        CHECK_EQ_U64(counts.allocs, calls);
        /* Allocation fails only after firmware validation/staging, before the
           loaded cartridge or published span can be replaced. */
        muhtari *snapshot = malloc(sizeof *snapshot);
        CHECK(snapshot != NULL);
        if (snapshot == NULL) {
            muhtari_destroy(m);
            return;
        }
        memcpy(snapshot, m, sizeof *snapshot);
        muhtari_media bad = media;
        bad.region = region == MUHTARI_REGION_PAL ? MUHTARI_REGION_NTSC : MUHTARI_REGION_PAL;
        bad.image_size = 0u;
        CHECK_EQ_U64(muhtari_load(m, &bad), MUHTARI_STATUS_ERR_INVALID_IMAGE);
        CHECK(memcmp(snapshot, m, sizeof *m) == 0);
        counts.fail_from = calls + 1u;
        media.region = region == MUHTARI_REGION_PAL ? MUHTARI_REGION_NTSC : MUHTARI_REGION_PAL;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_NO_MEMORY);
        CHECK_EQ_U64(counts.allocs, calls + 1u);
        CHECK(battery_of(m).data == before.data);
        CHECK_EQ_U64(battery_of(m).bytes, before.bytes);
        CHECK_EQ_U64(battery_of(m).generation, before.generation);
        CHECK_EQ_U64(m->effective_region, region);
        CHECK(memcmp(snapshot, m, sizeof *m) == 0);
        free(snapshot);
        counts.fail_from = 0u;
        calls = counts.allocs;
        run(m, NULL);
        CHECK_EQ_U64(counts.allocs, calls);
        muhtari_destroy(m);
        CHECK_EQ_U64(counts.frees, calls - 1u);
    }
}

static void battery_allocation_lifecycle(void)
{
    battery_allocation_region(MUHTARI_REGION_NTSC);
    battery_allocation_region(MUHTARI_REGION_PAL);
}

static void test_hsc_sizes(void)
{
    muhtari *m = make();
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    media.hsc_mode = MUHTARI_HSC_ON;
    uint32_t endpoints[] = {MUHTARI__MEDIA_SIZE_FIRST,
                            (uint32_t)offsetof(muhtari_media, hsc_mode),
                            (uint32_t)offsetof(muhtari_media, hsc_rom),
                            (uint32_t)offsetof(muhtari_media, hsc_rom_size),
                            (uint32_t)offsetof(muhtari_media, port),
                            (uint32_t)sizeof media};
    for (unsigned i = 0; i < sizeof endpoints / sizeof endpoints[0]; i++) {
        media.size = endpoints[i];
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(battery_of(m).hsc_attached,
                     endpoints[i] >= offsetof(muhtari_media, hsc_mode) + sizeof media.hsc_mode);
    }
    media.size = MUHTARI__MEDIA_SIZE_FIRST - 1u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    struct {
        muhtari_media media;
        uint8_t extra[8];
    } future;
    memset(&future, 0, sizeof future);
    future.media = media;
    future.media.size = (uint32_t)sizeof future;
    CHECK_EQ_U64(muhtari_load(m, &future.media), MUHTARI_STATUS_OK);
    future.extra[7] = 1u;
    CHECK_EQ_U64(muhtari_load(m, &future.media), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    struct {
        muhtari_battery_info info;
        uint8_t extra[8];
    } out;
    memset(&out, 0, sizeof out);
    out.info.size = MUHTARI__BATTERY_SIZE_FIRST;
    memset(out.extra, PAD_BYTE, sizeof out.extra);
    CHECK_EQ_U64(muhtari_get_battery(m, &out.info), MUHTARI_STATUS_OK);
    for (unsigned i = 0; i < sizeof out.extra; i++) {
        CHECK_EQ_HEX(out.extra[i], PAD_BYTE);
    }
    out.info.size = MUHTARI__BATTERY_SIZE_FIRST - 1u;
    CHECK_EQ_U64(muhtari_get_battery(m, &out.info), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    memset(&out, 0, sizeof out);
    out.info.size = (uint32_t)sizeof out;
    CHECK_EQ_U64(muhtari_get_battery(m, &out.info), MUHTARI_STATUS_OK);
    out.extra[0] = 1u;
    CHECK_EQ_U64(muhtari_get_battery(m, &out.info), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    CHECK_EQ_U64(muhtari_get_battery(NULL, &out.info), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_battery(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    muhtari_const_span rom;
    memset(&rom, 0, sizeof rom);
    rom.size = (uint32_t)sizeof rom;
    CHECK_EQ_U64(muhtari_get_hsc_rom(NULL, &rom), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_hsc_rom(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    rom.size = MUHTARI__CONST_SPAN_SIZE_FIRST - 1u;
    CHECK_EQ_U64(muhtari_get_hsc_rom(m, &rom), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    muhtari_destroy(m);
}

/* Real packets, both connectors and every opposite save placement. The
   control receives no refused calls; compare future CPU state and output,
   not merely the immediate setter result (embedding.md, Input). */
static void extended_safety_region(uint32_t region)
{
    static uint8_t pal_video[320u * 292u], pal_peer[320u * 292u];
    uint8_t *first_video = region == MUHTARI_REGION_PAL ? pal_video : video;
    uint8_t *second_video = region == MUHTARI_REGION_PAL ? pal_peer : video2;
    size_t picture_bytes = region == MUHTARI_REGION_PAL ? sizeof pal_video : sizeof video;
    static const uint32_t devices[] = {
        MUHTARI_PORT_LIGHTGUN,    MUHTARI_PORT_PADDLE,     MUHTARI_PORT_KEYPAD,
        MUHTARI_PORT_DRIVING,     MUHTARI_PORT_TRAKBALL,   MUHTARI_PORT_ST_MOUSE,
        MUHTARI_PORT_AMIGA_MOUSE, MUHTARI_PORT_SNES2ATARI, MUHTARI_PORT_MEGA7800};
    static const uint8_t scan[] = {0xADu, 0x80u, 0x02u, 0x8Du, 0x00u, 0x18u, 0xADu, 0x0Cu,
                                   0x00u, 0x8Du, 0x01u, 0x18u, 0x4Cu, 0x00u, 0xF0u};
    for (unsigned d = 0u; d < sizeof devices / sizeof devices[0]; d++) {
        for (unsigned p = 0u; p < 2u; p++) {
            for (unsigned layout = 0u; layout < 5u; layout++) {
                alloc_counts counts[2];
                muhtari *m[2] = {NULL, NULL};
                muhtari_battery_info original[2];
                make_cart(cart, scan, sizeof scan, 0u);
                muhtari_media media = media_for(cart, sizeof cart);
                media.region = region;
                media.port[p] = devices[d];
                media.port[1u - p] = layout == 0u          ? MUHTARI_PORT_JOYSTICK
                                     : (layout & 1u) != 0u ? MUHTARI_PORT_SAVEKEY
                                                           : MUHTARI_PORT_ATARIVOX;
                media.hsc_mode = layout >= 3u ? MUHTARI_HSC_ON : MUHTARI_HSC_OFF;
                muhtari_input_ex in = {0};
                in.size = (uint32_t)sizeof in;
                muhtari_port_input *port = &in.port[p];
                if (devices[d] == MUHTARI_PORT_PADDLE) {
                    port->paddle[0] = 65535u;
                    port->paddle[1] = 32768u;
                } else if (devices[d] == MUHTARI_PORT_KEYPAD) {
                    port->keypad = 0xBu;
                } else if (devices[d] == MUHTARI_PORT_LIGHTGUN) {
                    port->gun_x = 100u;
                    port->gun_y = 50u;
                    port->buttons = MUHTARI_BUTTON_1;
                } else if (devices[d] == MUHTARI_PORT_DRIVING ||
                           devices[d] == MUHTARI_PORT_TRAKBALL ||
                           devices[d] == MUHTARI_PORT_ST_MOUSE ||
                           devices[d] == MUHTARI_PORT_AMIGA_MOUSE) {
                    port->dx = INT32_MAX;
                    port->dy = devices[d] == MUHTARI_PORT_DRIVING ? 0 : INT32_MIN;
                } else {
                    port->buttons = 0xA55u;
                }
                for (unsigned j = 0u; j < 2u; j++) {
                    muhtari_config cfg = alloc_config(&counts[j]);
                    CHECK_EQ_U64(muhtari_create(&cfg, &m[j]), MUHTARI_STATUS_OK);
                    CHECK_EQ_U64(muhtari_load(m[j], &media), MUHTARI_STATUS_OK);
                    original[j] = battery_of(m[j]);
                    if (original[j].bytes != 0u)
                        memset(original[j].data, 0x69, original[j].bytes);
                    counts[j].fail_from = counts[j].allocs + 1u;
                    CHECK_EQ_U64(muhtari_set_input_ex(m[j], &in), MUHTARI_STATUS_OK);
                    muhtari__ports_latch(m[j]);
                    /* Effective row and adapter clocks leave history live. */
                    muhtari__bus_write(m[j], 0x0280u, 0u);
                    muhtari__bus_write(m[j], 0x0281u, 0xFFu);
                    muhtari__bus_write(m[j], 0x0281u, 0x55u);
                    muhtari__bus_write(m[j], 0x0281u, 0u);
                    unsigned shift = p == 0u ? 4u : 0u;
                    if (devices[d] == MUHTARI_PORT_LIGHTGUN) {
                        muhtari__bus_write(m[j], 0x20u, 15u);
                        uint64_t response = m[j]->ports.light[p].sample_tick + 64u;
                        CHECK(response > m[j]->bus.ticks);
                        m[j]->cpu.jammed = 1u;
                        while (m[j]->bus.ticks < response)
                            muhtari__cpu_step(m[j]);
                        m[j]->cpu.jammed = 0u;
                        CHECK_EQ_U64(m[j]->ports.light[p].low, 1u);
                    } else if (devices[d] == MUHTARI_PORT_SNES2ATARI ||
                               devices[d] == MUHTARI_PORT_MEGA7800) {
                        muhtari__bus_write(m[j], 0x0280u, 0u);
                        muhtari__bus_write(m[j], 0x0281u, (uint8_t)(3u << shift));
                        muhtari__bus_write(m[j], 0x0280u, (uint8_t)(2u << shift));
                        if (devices[d] == MUHTARI_PORT_SNES2ATARI) {
                            muhtari__bus_write(m[j], 0x0280u, 0u);
                            muhtari__bus_write(m[j], 0x0280u, (uint8_t)(1u << shift));
                        }
                        CHECK_EQ_U64(m[j]->ports.adapter[p].position, 1u);
                    } else if (devices[d] == MUHTARI_PORT_PADDLE ||
                               devices[d] == MUHTARI_PORT_KEYPAD) {
                        muhtari__bus_write(m[j], 1u, 0x80u);
                        muhtari__bus_write(m[j], 1u, 0u);
                        CHECK(m[j]->ports.pot[p][0].crossing_tick > m[j]->bus.ticks);
                    } else {
                        CHECK(m[j]->ports.motion[p][0].residual != 0);
                    }
                    /* A pending packet also owns one-shot displacement. */
                    CHECK_EQ_U64(muhtari_set_input_ex(m[j], &in), MUHTARI_STATUS_OK);
                }
                struct muhtari__ports before = m[0]->ports;
                for (unsigned fault = 0u; fault < 8u; fault++) {
                    muhtari_input_ex bad = in;
                    bad.port[p].buttons = 0u;
                    muhtari_port_input *other_port = &bad.port[1u - p];
                    if (fault == 0u)
                        bad.size = 3u;
                    if (fault == 1u)
                        bad.switches = 32u;
                    if (fault == 2u)
                        other_port->buttons = 4096u;
                    if (fault == 3u)
                        other_port->flags = 2u;
                    if (fault == 4u)
                        other_port->paddle[0] = 65536u;
                    if (fault == 5u)
                        other_port->dx = INT32_MIN;
                    if (fault == 6u)
                        other_port->device = 999u;
                    if (fault == 7u)
                        other_port->device =
                            layout == 0u ? MUHTARI_PORT_SAVEKEY : MUHTARI_PORT_UNPLUGGED;
                    CHECK(muhtari_set_input_ex(m[0], &bad) != MUHTARI_STATUS_OK);
                    CHECK(memcmp(&before, &m[0]->ports, sizeof before) == 0);
                }
                /* Peeks must preserve history, latches, PA7 and lag. */
                struct muhtari__riot riot = m[0]->riot;
                struct muhtari__tia tia = m[0]->tia;
                uint64_t ticks = m[0]->bus.ticks;
                for (unsigned n = 0u; n < 64u; n++) {
                    (void)muhtari__bus_peek(m[0], 0x0280u);
                    (void)muhtari__bus_peek(m[0], 0x0285u);
                    (void)muhtari__bus_peek(m[0], (uint16_t)(8u + n % 6u));
                }
                CHECK(memcmp(&before, &m[0]->ports, sizeof before) == 0);
                CHECK(memcmp(&riot, &m[0]->riot, sizeof riot) == 0);
                CHECK(memcmp(&tia, &m[0]->tia, sizeof tia) == 0);
                CHECK_EQ_U64(m[0]->bus.ticks, ticks);
                for (unsigned f = 0u; f < 3u; f++) {
                    int16_t first_audio[962], peer_audio[962];
                    muhtari_frame first, second;
                    frame_io(&first, first_video, WIDTH, first_audio, 962u);
                    frame_io(&second, second_video, WIDTH, peer_audio, 962u);
                    CHECK_EQ_U64(muhtari_run_frame(m[0], &first), MUHTARI_STATUS_OK);
                    CHECK_EQ_U64(muhtari_run_frame(m[1], &second), MUHTARI_STATUS_OK);
                    CHECK_EQ_U64(first.audio_count, second.audio_count);
                    CHECK(memcmp(first_video, second_video, picture_bytes) == 0);
                    CHECK(memcmp(first_audio, peer_audio,
                                 first.audio_count * sizeof first_audio[0]) == 0);
                    CHECK(memcmp(m[0]->ram, m[1]->ram, sizeof m[0]->ram) == 0);
                    CHECK(memcmp(&m[0]->cpu, &m[1]->cpu, sizeof m[0]->cpu) == 0);
                    CHECK(memcmp(&m[0]->ports, &m[1]->ports, sizeof m[0]->ports) == 0);
                    for (unsigned n = 0u; n < 6u; n++)
                        CHECK_EQ_HEX(muhtari__bus_peek(m[0], (uint16_t)(8u + n)),
                                     muhtari__bus_peek(m[1], (uint16_t)(8u + n)));
                }
                for (unsigned j = 0u; j < 2u; j++) {
                    CHECK_EQ_U64(counts[j].allocs, 2u);
                    CHECK_EQ_U64(counts[j].frees, 0u);
                    CHECK_EQ_U64(muhtari_load(m[j], &media), MUHTARI_STATUS_ERR_NO_MEMORY);
                    CHECK_EQ_U64(muhtari_power_cycle(m[j]), MUHTARI_STATUS_OK);
                    muhtari_battery_info after = battery_of(m[j]);
                    CHECK(after.data == original[j].data);
                    CHECK_EQ_U64(after.bytes, original[j].bytes);
                    CHECK_EQ_U64(after.layout_version, original[j].layout_version);
                    CHECK_EQ_U64(after.generation, original[j].generation);
                    for (size_t at = 0u; at < after.bytes; at++)
                        CHECK_EQ_HEX(after.data[at], 0x69u);
                    CHECK_EQ_U64(counts[j].allocs, 3u); /* one deliberate failed reload */
                    counts[j].fail_from = 0u;
                    CHECK_EQ_U64(muhtari_load(m[j], &media), MUHTARI_STATUS_OK);
                    after = battery_of(m[j]);
                    CHECK_EQ_U64(after.generation, 0u);
                    for (size_t at = 0u; at < after.bytes; at++)
                        CHECK_EQ_HEX(after.data[at], 0xFFu);
                    muhtari_destroy(m[j]);
                    CHECK_EQ_U64(counts[j].frees + 1u, counts[j].allocs);
                }
            }
        }
    }
}

static void extended_safety(void)
{
    extended_safety_region(MUHTARI_REGION_NTSC);
    extended_safety_region(MUHTARI_REGION_PAL);
}

static void extended_lifecycle(void)
{
    muhtari *m = make();
    /* Read SWCHA as the first instruction, before any VBLANK wait. */
    static const uint8_t read_pins[] = {0xADu, 0x80u, 0x02u, 0x8Du, 0x00u,
                                        0x18u, 0x4Cu, 0x06u, 0xF0u};
    make_cart(cart, read_pins, sizeof read_pins, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    media.port[0] = MUHTARI_PORT_JOYSTICK;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_JOYSTICK);
    muhtari_input_ex in;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    in.port[0].buttons = MUHTARI_BUTTON_UP;
    CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
    run(m, NULL);
    CHECK_EQ_HEX(m->ram[0], 0xEFu);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_JOYSTICK);
    in.port[0].device = MUHTARI_PORT_PROLINE;
    CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
    run(m, NULL);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_PROLINE);
    in.port[0].device = 0u;
    CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
    run(m, NULL);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_JOYSTICK);
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_JOYSTICK);
    run(m, NULL);
    CHECK_EQ_HEX(m->ram[0], 0xFFu);
    /* The legacy first short frame and Auto still ignore the load choice. */
    muhtari_input old;
    memset(&old, 0, sizeof old);
    old.size = (uint32_t)sizeof old;
    old.buttons[0] = MUHTARI_BUTTON_UP;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_set_input(m, &old), MUHTARI_STATUS_OK);
    run(m, NULL);
    CHECK_EQ_HEX(m->ram[0], 0xFFu);
    run(m, NULL);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_PROLINE);
    /* Both EEPROM identities and placements survive ordinary replacement,
       and every add/remove/move/replace refusal preserves the whole span. */
    for (unsigned p = 0u; p < 2u; p++) {
        for (unsigned kind = 0u; kind < 2u; kind++) {
            uint32_t serial = kind == 0u ? MUHTARI_PORT_SAVEKEY : MUHTARI_PORT_ATARIVOX;
            media.port[p] = serial;
            media.port[1u - p] = MUHTARI_PORT_JOYSTICK;
            media.hsc_mode = MUHTARI_HSC_ON;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            muhtari_battery_info b = battery_of(m);
            memset(b.data, 0x69, b.bytes);
            memset(&in, 0, sizeof in);
            in.size = (uint32_t)sizeof in;
            in.port[1u - p].device = MUHTARI_PORT_PROLINE;
            in.port[1u - p].buttons = MUHTARI_BUTTON_LEFT;
            CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
            run(m, NULL);
            CHECK_EQ_U64(muhtari__ports_device(m, 1u - p), MUHTARI_PORT_PROLINE);
            for (unsigned fault = 0u; fault < 5u; fault++) {
                muhtari_input_ex bad = in;
                if (fault == 0u)
                    bad.port[1u - p].device = serial;
                if (fault == 1u)
                    bad.port[p].device = MUHTARI_PORT_UNPLUGGED;
                if (fault == 2u)
                    bad.port[p].device = MUHTARI_PORT_PROLINE;
                if (fault == 3u)
                    bad.port[p].device = kind == 0u ? MUHTARI_PORT_ATARIVOX : MUHTARI_PORT_SAVEKEY;
                if (fault == 4u) {
                    bad.port[p].device = MUHTARI_PORT_UNPLUGGED;
                    bad.port[1u - p].device = serial;
                }
                struct muhtari__ports before = m->ports;
                uint64_t tick = m->bus.ticks;
                CHECK_EQ_U64(muhtari_set_input_ex(m, &bad), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
                CHECK(memcmp(&before, &m->ports, sizeof before) == 0);
                CHECK_EQ_U64(m->bus.ticks, tick);
            }
            CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(m->ports.buttons[1u - p], 0u);
            CHECK_EQ_U64(muhtari__ports_device(m, 1u - p), MUHTARI_PORT_JOYSTICK);
            muhtari_battery_info after = battery_of(m);
            CHECK(after.data == b.data);
            CHECK_EQ_U64(after.bytes, b.bytes);
            CHECK_EQ_U64(after.layout_version, b.layout_version);
            CHECK_EQ_U64(after.generation, b.generation);
            CHECK_EQ_U64(after.eeprom_port, p + 1u);
            CHECK_EQ_U64(after.eeprom_device, serial);
            for (size_t at = 0u; at < b.bytes; at++)
                CHECK_EQ_HEX(b.data[at], 0x69u);
        }
    }
    muhtari_destroy(m);
}

/* Probe keeps unsupported sound descriptive; load refuses before allocation. */
static void expansion_sound_refusals(void)
{
    alloc_counts counts;
    muhtari_config cfg = alloc_config(&counts);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    uint8_t image[128u + 32768u];
    size_t n = images_linear(image, 4u, 32768u);
    const uint8_t audio_bits[] = {8u, 16u, 32u};
    const uint32_t sounds[] = {MUHTARI_SOUND_YM2151, MUHTARI_SOUND_COVOX, 64u};
    for (unsigned i = 0u; i < 3u; i++) {
        image[67] = audio_bits[i];
        muhtari_cart_info info;
        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        CHECK_EQ_U64(muhtari_probe(image, n, &info), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(info.sound, sounds[i]);
        muhtari_media media = media_for(image, n);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
        CHECK_EQ_U64(counts.allocs, 1u);
    }
    /* Cart-type bits $4000, $0450, $0440 and $0800 must not combine: more than
       one primary, an XM $0800 owner, or the three-chip $4000 + $0440 cell.
       Every word stays refused under both expansions. */
    static const uint16_t conflicts[] = {0x8000u, 0x41u, 0x401u, 0x8441u};
    for (uint32_t expansion = MUHTARI_EXPANSION_XBOARD; expansion <= MUHTARI_EXPANSION_XM;
         expansion++) {
        for (unsigned i = 0u; i < sizeof conflicts / sizeof conflicts[0]; i++) {
            n = images_linear(image, 3u, 32768u);
            image[53] = (uint8_t)(conflicts[i] >> 8);
            image[54] = (uint8_t)conflicts[i];
            muhtari_media media = media_for(image, n);
            media.expansion = expansion;
            uint8_t *rom = m->cart.rom;
            uint32_t allocations = counts.allocs;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
            CHECK_EQ_U64(counts.allocs, allocations);
            CHECK(m->cart.rom == rom);
        }
    }
    /* $4000 is a cartridge chip under XM, not under XBoard. */
    n = images_linear(image, 3u, 32768u);
    image[53] = 0u;
    image[54] = 0x01u;
    muhtari_media media = media_for(image, n);
    media.expansion = MUHTARI_EXPANSION_XBOARD;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    CHECK_EQ_U64(counts.allocs, 1u);
    CHECK(m->cart.rom == NULL);
    media.expansion = MUHTARI_EXPANSION_XM;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(counts.allocs, 2u);
    CHECK_EQ_U64(counts.frees, 0u);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    muhtari_destroy(m);
}

/* Hardware endpoints and aliases are asserted through the real bus; the
   allocator and borrowed input checks cover the installation boundary. */
static void expansion_xboard(void)
{
    static uint8_t image[128u + 49152u];
    for (uint32_t region = MUHTARI_REGION_NTSC; region <= MUHTARI_REGION_PAL; region++) {
        alloc_counts counts;
        muhtari_config cfg = alloc_config(&counts);
        muhtari *m = NULL;
        CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
        size_t n = images_linear(image, 3u, 49152u);
        static const uint8_t program[] = {0xA9, 0x0B, 0x8D, 0x70, 0x04, 0xA9, 0x5C,
                                          0x8D, 0x00, 0x40, 0xAD, 0x00, 0x40, 0x8D,
                                          0x00, 0x18, 0x4C, 0x10, 0xF0};
        memcpy(image + 128u + 45056u, program, sizeof program);
        image[128u + 49148u] = 0u;
        image[128u + 49149u] = 0xF0u;
        muhtari_media media = media_for(image, n);
        media.region = region;
        media.expansion = MUHTARI_EXPANSION_XBOARD;
        media.hsc_mode = MUHTARI_HSC_ON;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(counts.alloc_size, 49152u + 131072u);
        CHECK_EQ_U64(m->cart.allocation_bytes, counts.alloc_size);
        CHECK_EQ_U64(m->cart.info.ram_size, 0u);
        CHECK_EQ_U64(m->cart.expansion.control, 0u);
        CHECK_EQ_U64(m->synth.pokeys, 1u);
        CHECK_EQ_U64(m->cart.pokey_at[0], 0x0450u);
        run(m, NULL);
        CHECK_EQ_U64(m->ram[0], 0x5Cu);
        CHECK_EQ_U64(m->cart.expansion.control, 0x0Bu);
        muhtari_input input;
        memset(&input, 0, sizeof input);
        input.size = (uint32_t)sizeof input;
        input.switches = MUHTARI_SWITCH_RESET;
        CHECK_EQ_U64(muhtari_set_input(m, &input), MUHTARI_STATUS_OK);
        run(m, NULL);
        CHECK_EQ_U64(m->cart.expansion.control, 0x0Bu);
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(muhtari__bus_read(m, 0x4000u), image[128]);
        muhtari__bus_write(m, 0x0451u, 0x1Fu);
        CHECK_EQ_U64(m->pokey[0].channel[0].audc, 0u);
        muhtari_span physical_span;
        memset(&physical_span, 0, sizeof physical_span);
        physical_span.size = (uint32_t)sizeof physical_span;
        CHECK_EQ_U64(muhtari_get_memory(m, MUHTARI_MEMORY_EXPANSION_RAM, &physical_span),
                     MUHTARI_STATUS_OK);
        CHECK_EQ_U64(physical_span.bytes, 131072u);
        uint8_t *physical = physical_span.data;
        CHECK(physical == m->cart.expansion.ram);
        for (unsigned bank = 0u; bank < 8u; bank++) {
            for (unsigned alias = 0u; alias < 16u; alias++) {
                muhtari__bus_write(m, (uint16_t)(0x0470u + alias), (uint8_t)(8u + bank));
                CHECK_EQ_U64(muhtari__bus_read(m, 0x4000u), alias == 0u ? 0u : bank + 1u);
                muhtari__bus_write(m, 0x4000u, (uint8_t)(bank + 1u));
                muhtari__bus_write(m, 0x7FFFu, (uint8_t)(bank + 0x80u));
                CHECK_EQ_U64(muhtari__cart_dma_read(m, 0x7FFFu, m->bus.ticks), bank + 0x80u);
                CHECK_EQ_U64(physical[bank * 16384u], bank + 1u);
                CHECK_EQ_U64(physical[(bank + 1u) * 16384u - 1u], bank + 0x80u);
                CHECK_EQ_U64(muhtari_get_memory(m, MUHTARI_MEMORY_EXPANSION_RAM, &physical_span),
                             MUHTARI_STATUS_OK);
                CHECK(physical_span.data == physical);
                CHECK_EQ_U64(physical_span.bytes, 131072u);
            }
        }
        for (unsigned bank = 0u; bank < 8u; bank++) {
            muhtari__bus_write(m, 0x047Fu, (uint8_t)bank);
            CHECK_EQ_U64(muhtari__bus_read(m, 0x4000u), image[128]);
            muhtari__bus_write(m, 0x4000u, 0xEEu);
            muhtari__bus_write(m, 0x0470u, (uint8_t)(8u + bank));
            CHECK_EQ_U64(muhtari__bus_read(m, 0x4000u), bank + 1u);
        }
        muhtari__bus_write(m, 0x0470u, 0x10u);
        muhtari__bus_write(m, 0x0451u, 0x1Fu);
        CHECK_EQ_U64(m->pokey[0].channel[0].audc, 0x1Fu);
        muhtari__bus_write(m, 0x0470u, 0u);
        muhtari__bus_write(m, 0x0451u, 0u);
        CHECK_EQ_U64(m->pokey[0].channel[0].audc, 0x1Fu);
        CHECK_EQ_U64(m->synth.pokeys, 1u);
        uint64_t cycle = m->pokey[0].cycle;
        for (unsigned i = 0u; i < 64u; i++)
            (void)muhtari__bus_read(m, 0x8000u);
        CHECK(m->pokey[0].cycle > cycle);
        muhtari_battery_info battery = battery_of(m);
        battery.data[0] = 0x5Au;
        uint32_t calls = counts.allocs;
        muhtari_media invalid = media;
        invalid.expansion = 4u;
        CHECK_EQ_U64(muhtari_load(m, &invalid), MUHTARI_STATUS_ERR_ARGUMENT);
        CHECK_EQ_U64(counts.allocs, calls);
        CHECK(m->cart.expansion.ram == physical);
        CHECK_EQ_U64(battery_of(m).data[0], 0x5Au);
        counts.fail_from = calls + 1u;
        invalid = media;
        invalid.expansion = MUHTARI_EXPANSION_OFF;
        CHECK_EQ_U64(muhtari_load(m, &invalid), MUHTARI_STATUS_ERR_NO_MEMORY);
        CHECK(m->cart.expansion.ram == physical);
        CHECK_EQ_U64(m->cart.expansion.kind, MUHTARI_EXPANSION_XBOARD);
        CHECK_EQ_U64(physical[131071], 0x87u);
        CHECK_EQ_U64(battery_of(m).data[0], 0x5Au);
        counts.fail_from = 0u;
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        CHECK(m->cart.expansion.ram == physical);
        CHECK_EQ_U64(m->cart.expansion.kind, MUHTARI_EXPANSION_XBOARD);
        CHECK_EQ_U64(m->cart.expansion.control, 0u);
        CHECK_EQ_U64(physical[131071], 0u);
        CHECK_EQ_U64(battery_of(m).data[0], 0x5Au);
        CHECK_EQ_U64(battery_of(m).generation, battery.generation);
        CHECK_EQ_U64(counts.allocs, calls + 1u);
        /* All three sources borrow the backing that a successful reload frees. */
        images_headerless(physical, 32768u);
        memset(physical + 32768u, 0xA6, 4096u);
        physical[32768u + 4092u] = 0u;
        physical[32768u + 4093u] = 0xF0u;
        memset(physical + 65536u, 0xFF, 4096u);
        physical[65536u + 0x900u] = 0xC6u;
        physical[65536u + 0x904u] = 0xFEu;
        media.image = physical;
        media.image_size = 32768u;
        media.bios = physical + 32768u;
        media.bios_size = 4096u;
        media.hsc_rom = physical + 65536u;
        media.hsc_rom_size = 4096u;
        media.expansion = MUHTARI_EXPANSION_OFF;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(counts.free_size, 49152u + 131072u);
        CHECK_EQ_U64(m->bios[0], 0xA6u);
        CHECK_EQ_U64(m->battery.rom[0x900], 0xC6u);
        CHECK_EQ_U64(m->cart.expansion.kind, MUHTARI_EXPANSION_OFF);
        CHECK(m->cart.expansion.ram == NULL);
        CHECK_EQ_U64(m->cart.allocation_bytes, 32768u);
        muhtari_destroy(m);
        CHECK_EQ_U64(counts.frees + 1u, counts.allocs);
    }
}

static void expansion_transactions(void);
static void expansion_borrowed(void);

static void test_load_keeps_previous(void)
{
    expansion_transactions();
    expansion_borrowed();
    expansion_sound_refusals();
    expansion_xboard();
    extended_lifecycle();
    hsc_tracer();
    muhtari *a = make();
    muhtari *b = make();
    load_program(a, prog_count, sizeof prog_count);
    load_program(b, prog_count, sizeof prog_count);
    run(a, video);
    run(b, video2);

    muhtari_media media = media_for(other, images_2600(other, 4096u));
    CHECK_EQ_U64(muhtari_load(a, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_2600);
    make_cart(other, prog_idle, sizeof prog_idle, 1u);
    media = media_for(other, sizeof other);
    media.region = 3u;
    CHECK_EQ_U64(muhtari_load(a, &media), MUHTARI_STATUS_ERR_ARGUMENT);
    make_cart(other, prog_idle, sizeof prog_idle, 0u);
    media.region = MUHTARI_REGION_PAL;
    media.bios = bios;
    media.bios_size = 8192u;
    CHECK_EQ_U64(muhtari_load(a, &media), MUHTARI_STATUS_ERR_INVALID_BIOS);
    media.region = 0u;
    media.bios = bios;
    media.bios_size = 8192u;
    CHECK_EQ_U64(muhtari_load(a, &media), MUHTARI_STATUS_ERR_INVALID_BIOS);

    run(a, video);
    run(b, video2);
    char ha[65], hb[65];
    hash_hex(video, FRAME_BYTES, ha);
    hash_hex(video2, FRAME_BYTES, hb);
    check_str("frame 2 after refused loads", ha, hb);
    CHECK(memcmp(a->ram, b->ram, sizeof a->ram) == 0);
    CHECK(a->ram[0] != 0u);
    CHECK_EQ_U64(a->bios_size, 0);
    muhtari_destroy(a);
    muhtari_destroy(b);
}

/* An empty image, and a NULL one with a size, are refused before anything
   is allocated. */
static void test_load_empty_refused(void)
{
    alloc_counts c;
    muhtari_config cfg = alloc_config(&c);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    muhtari_media media = media_for(cart, 0u);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_IMAGE);
    media = media_for(NULL, 0u);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_IMAGE);
    media = media_for(NULL, CART_SIZE);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_ARGUMENT);
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    media = media_for(cart, sizeof cart);
    media.bios_size = 4096u; /* a size with no BIOS */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_load(NULL, &media), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_load(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(c.allocs, 1);
    CHECK(m->cart.rom == NULL);
    muhtari_destroy(m);
}

/* A BIOS must be 4 KiB or 16 KiB with its reset vector inside it; a valid
   one is copied into the instance and allocates nothing. */
static void test_load_invalid_bios(void)
{
    alloc_counts c;
    muhtari_config cfg = alloc_config(&c);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    make_cart(cart, prog_idle, sizeof prog_idle, 0u);
    muhtari_media media = media_for(cart, sizeof cart);
    media.bios = bios;
    memset(bios, 0xEA, sizeof bios);
    static const size_t bad_sizes[] = {0u, 4095u, 8192u};
    for (size_t i = 0; i < sizeof bad_sizes / sizeof bad_sizes[0]; i++) {
        media.bios_size = bad_sizes[i];
        bios[bad_sizes[i] > 3u ? bad_sizes[i] - 3u : 0u] = 0xF0u;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_BIOS);
    }
    media.bios_size = 16384u;
    bios[16380] = 0x00u; /* reset vector $0000 */
    bios[16381] = 0x00u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_BIOS);
    bios[16381] = 0xBFu; /* $BF00, below $C000 */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_BIOS);
    CHECK_EQ_U64(c.allocs, 1);

    bios[16381] = 0xC0u; /* $C000 */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->bios_size, 16384);
    CHECK(memcmp(m->bios, bios, sizeof bios) == 0);
    media.bios_size = 4096u;
    bios[4092] = 0x00u; /* $F000 */
    bios[4093] = 0xF0u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->bios_size, 4096);
    CHECK_EQ_U64(c.allocs, 3); /* the instance and two ROM copies */
    muhtari_destroy(m);
}

static muhtari_input input_of(uint32_t buttons0, uint32_t switches)
{
    muhtari_input in;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    in.buttons[0] = buttons0;
    in.switches = switches;
    return in;
}

/* Unknown bits and devices are refused and change nothing. */
static void test_set_input_validates(void)
{
    muhtari *m = make();
    load_program(m, prog_idle, sizeof prog_idle);
    muhtari_input ok = input_of(MUHTARI_BUTTON_UP | MUHTARI_BUTTON_2, MUHTARI_SWITCH_PAUSE);
    ok.device[1] = MUHTARI_PORT_JOYSTICK;
    CHECK_EQ_U64(muhtari_set_input(m, &ok), MUHTARI_STATUS_OK);
    struct muhtari__ports before = m->ports;

    muhtari_input in = input_of(0x40u, 0u);
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_ARGUMENT);
    in = input_of(0u, 0u);
    in.buttons[1] = 0x80000000u;
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_ARGUMENT);
    in = input_of(0u, 0x20u);
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_ARGUMENT);
    in = input_of(0u, 0u);
    in.device[1] = MUHTARI_PORT_PADDLE;
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
    in.device[1] = 13u; /* no device has this code */
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_ARGUMENT);
    in.device[1] = 0u;
    CHECK_EQ_U64(muhtari_set_input(NULL, &in), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_set_input(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    in.size = 4u;
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_ERR_STRUCT_SIZE);
    CHECK(memcmp(&m->ports, &before, sizeof before) == 0);

    /* The devices resolve: the header's ProLine for 0, the host's choice
       otherwise, and nothing before the input applies. */
    CHECK_EQ_U64(muhtari__ports_device(m, 1u), MUHTARI_PORT_PROLINE);
    run(m, NULL);
    run(m, NULL);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_PROLINE);
    CHECK_EQ_U64(muhtari__ports_device(m, 1u), MUHTARI_PORT_JOYSTICK);
    in = input_of(0u, 0u);
    in.device[0] = MUHTARI_PORT_UNPLUGGED;
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_OK);
    run(m, NULL);
    CHECK_EQ_U64(muhtari__ports_device(m, 0u), MUHTARI_PORT_UNPLUGGED);
    muhtari_destroy(m);
}

/* Input set after the load, which leaves the beam mid-frame, reaches the
   machine at the next VBLANK start, the start of frame 2; of two inputs
   set before it, the second applies. */
static void test_set_input_latched_at_vblank(void)
{
    muhtari *m = make();
    load_program(m, prog_idle, sizeof prog_idle);
    muhtari_input a = input_of(MUHTARI_BUTTON_LEFT, MUHTARI_SWITCH_RESET);
    muhtari_input b = input_of(MUHTARI_BUTTON_1, MUHTARI_SWITCH_LEFT_DIFFICULTY_A);
    CHECK_EQ_U64(muhtari_set_input(m, &a), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_set_input(m, &b), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->ports.buttons[0], 0);
    run(m, NULL); /* frame 1: hand-off to VBLANK start */
    CHECK_EQ_U64(m->ports.buttons[0], 0);
    CHECK_EQ_U64(m->ports.switches, 0);
    run(m, NULL); /* frame 2 starts at VBLANK start */
    CHECK_EQ_U64(m->ports.buttons[0], MUHTARI_BUTTON_1);
    CHECK_EQ_U64(m->ports.switches, MUHTARI_SWITCH_LEFT_DIFFICULTY_A);
    CHECK_EQ_U64(m->ports.pending, 0);
    /* From then on every frame starts at a VBLANK start. */
    CHECK_EQ_U64(muhtari_set_input(m, &a), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->ports.buttons[0], MUHTARI_BUTTON_1);
    run(m, NULL);
    CHECK_EQ_U64(m->ports.buttons[0], MUHTARI_BUTTON_LEFT);
    CHECK_EQ_U64(m->ports.switches, MUHTARI_SWITCH_RESET);
    muhtari_destroy(m);
}

static muhtari_span span_of(muhtari *m, uint32_t kind, muhtari_status want)
{
    muhtari_span span;
    memset(&span, 0, sizeof span);
    span.size = (uint32_t)sizeof span;
    CHECK_EQ_U64(muhtari_get_memory(m, kind, &span), want);
    return span;
}

/* Load failures must preserve both the published views and unobserved CPU,
   device and filter history. Only unpublished firmware staging may change. */
static void load_unchanged(muhtari *m, const muhtari *saved, const uint8_t *backing)
{
    CHECK(memcmp(m, saved, offsetof(muhtari, hsc_load_rom)) == 0);
    size_t at = offsetof(muhtari, ports);
    CHECK(memcmp((const uint8_t *)m + at, (const uint8_t *)saved + at, sizeof *m - at) == 0);
    CHECK(memcmp(m->cart.rom, backing, m->cart.allocation_bytes) == 0);
    for (uint32_t kind = MUHTARI_MEMORY_SYSTEM_RAM; kind <= MUHTARI_MEMORY_EXPANSION_RAM; kind++) {
        muhtari_span live = span_of(m, kind, MUHTARI_STATUS_OK);
        muhtari_span old = span_of((muhtari *)(uintptr_t)saved, kind, MUHTARI_STATUS_OK);
        /* Instance-owned spans point into the snapshot; physical cart spans
           must keep their actual old addresses, not just equal contents. */
        if (kind >= MUHTARI_MEMORY_CART_RAM)
            CHECK(live.data == old.data);
        CHECK_EQ_U64(live.bytes, old.bytes);
        if (kind < MUHTARI_MEMORY_CART_RAM)
            CHECK(memcmp(live.data, old.data, live.bytes) == 0);
    }
    muhtari_info live = {0}, old = {0};
    live.size = old.size = (uint32_t)sizeof live;
    CHECK_EQ_U64(muhtari_get_info(m, &live), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_get_info(saved, &old), MUHTARI_STATUS_OK);
    CHECK(memcmp(&live, &old, sizeof live) == 0);
    muhtari_battery_info battery = battery_of(m), prior = battery_of((muhtari *)(uintptr_t)saved);
    CHECK(battery.data == (prior.bytes != 0u ? m->battery.data : NULL));
    prior.data = battery.data;
    CHECK(memcmp(&battery, &prior, sizeof battery) == 0);
    muhtari_const_span firmware = {0};
    firmware.size = (uint32_t)sizeof firmware;
    CHECK_EQ_U64(muhtari_get_hsc_rom(m, &firmware), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(firmware.bytes, saved->battery.hsc_attached != 0u ? 4096u : 0u);
    CHECK(firmware.data == (firmware.bytes != 0u ? m->battery.rom : NULL));
}

struct load_raw {
    uint64_t hash, count;
    uint32_t audible_sources;
};

static void load_raw_event(void *user, uint64_t tick, uint8_t source, uint16_t level)
{
    struct load_raw *raw = user;
    raw->hash = (raw->hash * UINT64_C(1099511628211)) ^ tick;
    raw->hash = (raw->hash * UINT64_C(1099511628211)) ^ source;
    raw->hash = (raw->hash * UINT64_C(1099511628211)) ^ level;
    raw->count++;
    if (level != 0u)
        raw->audible_sources |= 1u << source;
}

static void load_continue(muhtari *a, muhtari *b)
{
    static uint8_t pictures[2][320u * 292u];
    int16_t samples[2][962];
    muhtari_frame frames[2];
    frame_io(&frames[0], pictures[0], WIDTH, samples[0], 962u);
    frame_io(&frames[1], pictures[1], WIDTH, samples[1], 962u);
    CHECK_EQ_U64(muhtari_run_frame(a, &frames[0]), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_run_frame(b, &frames[1]), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(frames[0].audio_count, frames[1].audio_count);
    CHECK(memcmp(samples[0], samples[1], frames[0].audio_count * sizeof(int16_t)) == 0);
    size_t pixels = WIDTH * (a->effective_region == MUHTARI_REGION_PAL ? 292u : HEIGHT);
    CHECK(memcmp(pictures[0], pictures[1], pixels) == 0);
    CHECK(memcmp(&a->cpu, &b->cpu, sizeof a->cpu) == 0);
    CHECK(memcmp(&a->synth, &b->synth, sizeof a->synth) == 0);
    CHECK(memcmp(a->pokey, b->pokey, sizeof a->pokey) == 0);
    CHECK(memcmp(a->ram, b->ram, sizeof a->ram) == 0);
    CHECK_EQ_U64(a->frames, b->frames);
    CHECK_EQ_U64(a->bus.ticks, b->bus.ticks);
}

/* Own executable firmware, not console bytes. It keeps BIOS visible and
   produces distinguishable RAM and TIA history in either television region. */
static void load_firmware(uint8_t *bytes, size_t n, uint8_t marker)
{
    memset(bytes, 0xEA, n);
    const uint8_t code[] = {0x78,   0xD8, 0xA9, 3,    0x85, 1,    0xA9, 0x7F, 0x85, 0x3C, 0xA9,
                            marker, 0x8D, 0,    0x20, 0xA9, 4,    0x85, 0x15, 0xA9, 5,    0x85,
                            0x17,   0xA9, 15,   0x85, 0x19, 0xEE, 1,    0x20, 0x4C, 27,   0xF0};
    memcpy(bytes + n - 4096u, code, sizeof code);
    images_footer(bytes, n);
    bytes[n - 4u] = 0u;
    bytes[n - 3u] = 0xF0u;
}

static void expansion_transactions(void)
{
    static uint8_t image[128u + 1048576u], bad_image[128u + 106496u];
    static uint8_t backing[1212416u], firmware[4096u], next_firmware[4096u], bad_bios[4096u];
    static muhtari saved;
    static const uint32_t halves[] = {32u, 48u, 52u, 128u, 256u, 512u};
    load_firmware(firmware, sizeof firmware, 0x31u);
    load_firmware(next_firmware, sizeof next_firmware, 0x72u);
    memcpy(bad_bios, next_firmware, sizeof bad_bios);
    bad_bios[4092] = bad_bios[4093] = 0u;
    for (unsigned h = 0u; h < sizeof halves / sizeof halves[0]; h++)
        for (unsigned ram = 0u; ram < 3u; ram++) {
            if ((halves[h] == 48u || halves[h] == 52u) && ram != 0u)
                continue;
            for (uint32_t expansion = MUHTARI_EXPANSION_OFF; expansion <= MUHTARI_EXPANSION_XM;
                 expansion++)
                for (unsigned layout = 0u; layout < 4u; layout++)
                    for (uint32_t region = MUHTARI_REGION_NTSC; region <= MUHTARI_REGION_PAL;
                         region++) {
                        if (halves[h] == 52u && (layout & 1u) != 0u)
                            continue;
                        alloc_counts counts[2];
                        muhtari *m[2] = {NULL, NULL};
                        struct load_raw raw[2] = {0};
                        size_t n = images_bankset(image, halves[h], ram == 2u ? 3u : (uint8_t)ram);
                        muhtari_media media = media_for(image, n);
                        media.expansion = expansion;
                        media.region = region;
                        media.bios = firmware;
                        media.bios_size = sizeof firmware;
                        media.hsc_mode = (layout & 1u) != 0u ? MUHTARI_HSC_ON : MUHTARI_HSC_OFF;
                        if ((layout & 1u) != 0u) {
                            media.hsc_rom = firmware;
                            media.hsc_rom_size = sizeof firmware;
                        }
                        if ((layout & 2u) != 0u)
                            media.port[1] = MUHTARI_PORT_SAVEKEY;
                        for (unsigned j = 0u; j < 2u; j++) {
                            muhtari_config cfg = alloc_config(&counts[j]);
                            counts[j].check_sizes = 1u;
                            CHECK_EQ_U64(muhtari_create(&cfg, &m[j]), MUHTARI_STATUS_OK);
                            CHECK_EQ_U64(muhtari__synth_observe(m[j], load_raw_event, &raw[j]),
                                         MUHTARI_STATUS_OK);
                            CHECK_EQ_U64(muhtari_load(m[j], &media), MUHTARI_STATUS_OK);
                            if (m[j]->cart.ram != NULL)
                                memset(m[j]->cart.ram, 0x56, m[j]->cart.info.ram_size);
                            if (m[j]->cart.expansion.ram != NULL)
                                memset(m[j]->cart.expansion.ram, 0x87, 131072u);
                            memset(m[j]->battery.data, 0x69, sizeof m[j]->battery.data);
                            m[j]->battery.generation = 17u;
                        }
                        load_continue(m[0], m[1]);
                        memcpy(&saved, m[0], sizeof saved);
                        memcpy(backing, m[0]->cart.rom, m[0]->cart.allocation_bytes);
                        uint32_t frees = counts[0].frees;
                        size_t live = counts[0].live_bytes;
                        for (unsigned fault = 0u; fault < 15u; fault++) {
                            uint32_t attempts = counts[0].allocs;
                            muhtari_media bad = media;
                            muhtari_status want = MUHTARI_STATUS_ERR_ARGUMENT;
                            bad.bios = next_firmware;
                            if (bad.hsc_rom != NULL)
                                bad.hsc_rom = next_firmware;
                            if (fault == 0u)
                                bad.expansion = 4u;
                            if (fault == 1u)
                                bad.region = 3u;
                            if (fault == 2u) {
                                bad.size = MUHTARI__MEDIA_SIZE_FIRST - 1u;
                                want = MUHTARI_STATUS_ERR_STRUCT_SIZE;
                            }
                            if (fault == 3u) {
                                bad.image_size = n - 1u;
                                want = MUHTARI_STATUS_ERR_TRUNCATED_IMAGE;
                            }
                            if (fault == 4u) {
                                bad.bios_size = 4095u;
                                want = MUHTARI_STATUS_ERR_INVALID_BIOS;
                            }
                            if (fault == 5u) {
                                bad.hsc_mode = 3u;
                                want = MUHTARI_STATUS_ERR_INVALID_HSC;
                            }
                            if (fault == 6u) {
                                bad.hsc_rom = next_firmware;
                                bad.hsc_rom_size = 4095u;
                                want = MUHTARI_STATUS_ERR_INVALID_HSC;
                            }
                            if (fault == 7u) {
                                bad.port[0] = 999u;
                                want = MUHTARI_STATUS_ERR_ARGUMENT;
                            }
                            if (fault == 8u) {
                                bad.port[0] = bad.port[1] = MUHTARI_PORT_SAVEKEY;
                                want = MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE;
                            }
                            if (fault >= 9u && fault <= 11u) {
                                bad.image = bad_image;
                                bad.image_size = images_bankset(bad_image, fault == 9u ? 52u : 32u,
                                                                fault == 9u ? 3u : 0u);
                                want = MUHTARI_STATUS_ERR_INVALID_IMAGE;
                                if (fault == 10u) {
                                    bad_image[67] = 0x20u;
                                    want = MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE;
                                }
                                if (fault == 11u) {
                                    bad_image[67] = 5u;
                                    bad.expansion = MUHTARI_EXPANSION_XBOARD;
                                    want = MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE;
                                }
                            }
                            if (fault == 12u) {
                                bad.bios = bad_bios;
                                want = MUHTARI_STATUS_ERR_INVALID_BIOS;
                            }
                            if (fault >= 13u) {
                                counts[0].fail_from = attempts + 1u;
                                want = MUHTARI_STATUS_ERR_NO_MEMORY;
                            }
                            if (fault == 13u) {
                                bad.size = (uint32_t)(offsetof(muhtari_media, expansion) +
                                                      sizeof bad.expansion - 1u);
                                bad.expansion = UINT32_MAX;
                            }
                            CHECK_EQ_U64(muhtari_load(m[0], &bad), want);
                            CHECK_EQ_U64(counts[0].allocs, attempts + (fault >= 13u ? 1u : 0u));
                            CHECK_EQ_U64(counts[0].frees, frees);
                            CHECK_EQ_U64(counts[0].live_bytes, live);
                            load_unchanged(m[0], &saved, backing);
                        }
                        CHECK_EQ_U64(raw[0].hash, raw[1].hash);
                        CHECK_EQ_U64(raw[0].count, raw[1].count);
                        load_continue(m[0], m[1]);
                        CHECK_EQ_U64(raw[0].hash, raw[1].hash);
                        CHECK_EQ_U64(raw[0].count, raw[1].count);
                        if (raw[0].count == 0u)
                            fprintf(stderr,
                                    "silent half=%u ram=%u expansion=%u layout=%u region=%u pc=%x "
                                    "tia=%u/%u/%u\n",
                                    halves[h], ram, expansion, layout, region, m[0]->cpu.pc,
                                    m[0]->tia.channel[0].audc, m[0]->tia.channel[0].audf,
                                    m[0]->tia.channel[0].audv);
                        CHECK(raw[0].count != 0u);
                        for (unsigned j = 0u; j < 2u; j++) {
                            CHECK_EQ_U64(muhtari_power_cycle(m[j]), MUHTARI_STATUS_OK);
                        }
                        load_continue(m[0], m[1]);
                        CHECK_EQ_U64(m[0]->ram[0x800u], 0x31u);
                        for (unsigned j = 0u; j < 2u; j++) {
                            muhtari_destroy(m[j]);
                            CHECK_EQ_U64(counts[j].size_errors, 0u);
                            CHECK_EQ_U64(counts[j].live_bytes, 0u);
                            CHECK_EQ_U64(counts[j].allocs, counts[j].frees + (j == 0u ? 2u : 0u));
                        }
                    }
        }
}

/* Borrow the same owned program as image, BIOS and HSC from each live kind.
   Retired allocations stay poisoned until destroy; embedded sources are
   cleared by successful load/power, making a late consume equally visible. */
static void expansion_borrowed(void)
{
    static uint8_t image[128u + 65536u], firmware[16384u], copies[3][16384u];
    static uint8_t backing[65536u + 32768u + 131072u];
    static muhtari saved;
    for (uint32_t expansion = MUHTARI_EXPANSION_OFF; expansion <= MUHTARI_EXPANSION_XM; expansion++)
        for (uint32_t region = MUHTARI_REGION_NTSC; region <= MUHTARI_REGION_PAL; region++)
            for (unsigned source = 0u; source < 7u; source++) {
                if (source == 2u && expansion == MUHTARI_EXPANSION_OFF)
                    continue;
                alloc_counts counts;
                muhtari_config cfg = alloc_config(&counts);
                counts.check_sizes = counts.poison_frees = 1u;
                muhtari *m = NULL, *control = make();
                CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
                load_firmware(firmware, sizeof firmware, 0x72u);
                size_t n = images_bankset(image, 32u, 3u);
                /* Install immutable ROM/HSC/BIOS sources with candidate bytes already
                   present; the mutable storage cases write through public spans. */
                memcpy(image + 128u, firmware, sizeof firmware);
                muhtari_media media = media_for(image, n);
                media.expansion = expansion;
                media.region = region;
                media.hsc_rom = firmware + 12288u;
                media.hsc_rom_size = 4096u;
                media.bios = firmware;
                media.bios_size = sizeof firmware;
                media.port[1] = MUHTARI_PORT_SAVEKEY;
                CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
                const uint8_t *borrowed;
                size_t bytes = source == 4u || source == 6u ? 4096u : 16384u;
                if (source == 0u)
                    borrowed = m->cart.rom;
                else if (source == 1u)
                    borrowed = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK).data;
                else if (source == 2u)
                    borrowed = span_of(m, MUHTARI_MEMORY_EXPANSION_RAM, MUHTARI_STATUS_OK).data;
                else if (source == 3u)
                    borrowed = battery_of(m).data;
                else if (source == 4u)
                    borrowed = m->battery.rom;
                else if (source == 5u)
                    borrowed = m->bios;
                else
                    borrowed = span_of(m, MUHTARI_MEMORY_SYSTEM_RAM, MUHTARI_STATUS_OK).data;
                if ((source >= 1u && source <= 3u) || source == 6u)
                    memcpy((uint8_t *)(uintptr_t)borrowed, firmware + sizeof firmware - bytes,
                           bytes);
                memcpy(copies[0], borrowed, bytes);
                memcpy(copies[1], borrowed, bytes);
                memcpy(copies[2], borrowed + bytes - 4096u, 4096u);
                muhtari_media candidate = media_for(borrowed, bytes);
                candidate.region = region;
                candidate.expansion = expansion;
                candidate.bios = borrowed;
                candidate.bios_size = bytes;
                candidate.hsc_rom = borrowed + bytes - 4096u;
                candidate.hsc_rom_size = 4096u;
                memcpy(&saved, m, sizeof saved);
                memcpy(backing, m->cart.rom, m->cart.allocation_bytes);
                counts.fail_from = counts.allocs + 1u;
                CHECK_EQ_U64(muhtari_load(m, &candidate), MUHTARI_STATUS_ERR_NO_MEMORY);
                load_unchanged(m, &saved, backing);
                CHECK_EQ_U64(counts.frees, 0u);
                /* Execute the failed-load machine against an independent copy of its
                   original selection, firmware, volatile storage and battery state. */
                CHECK_EQ_U64(muhtari_load(control, &media), MUHTARI_STATUS_OK);
                memcpy(control->cart.rom, backing, m->cart.allocation_bytes);
                memcpy(&control->battery, &saved.battery, sizeof saved.battery);
                memcpy(control->ram, saved.ram, sizeof saved.ram);
                load_continue(m, control);
                if (source == 1u || source == 2u || source == 3u || source == 6u)
                    memcpy((uint8_t *)(uintptr_t)borrowed, copies[0], bytes);
                counts.fail_from = 0u;
                size_t old_bytes = m->cart.allocation_bytes;
                CHECK_EQ_U64(muhtari_load(m, &candidate), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(counts.free_size, old_bytes);
                CHECK(memcmp(m->cart.rom, copies[0], bytes) == 0);
                CHECK(memcmp(m->bios, copies[1], bytes) == 0);
                CHECK(memcmp(m->battery.rom, copies[2], 4096u) == 0);
                candidate.image = copies[0];
                candidate.bios = copies[1];
                candidate.hsc_rom = copies[2];
                CHECK_EQ_U64(muhtari_load(control, &candidate), MUHTARI_STATUS_OK);
                load_continue(m, control);
                CHECK_EQ_U64(m->ram[0x800u], 0x72u);
                CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(muhtari_power_cycle(control), MUHTARI_STATUS_OK);
                load_continue(m, control);
                CHECK_EQ_U64(m->ram[0x800u], 0x72u);
                muhtari_destroy(control);
                muhtari_destroy(m);
                CHECK_EQ_U64(counts.live_bytes, 0u);
                CHECK_EQ_U64(counts.size_errors, 0u);
                CHECK_EQ_U64(counts.allocs, counts.frees + 1u);
                count_release_retired(&counts);
            }
}

/* Exercise the real maximum backing in the existing long-run contract.
   Setup allocates observation storage before load. Every later public
   observer, gate/page write, power cycle and frame must use that storage. */
static void expansion_noalloc(void)
{
    static uint8_t image[128u + 1048576u];
    for (uint32_t expansion = MUHTARI_EXPANSION_OFF; expansion <= MUHTARI_EXPANSION_XM; expansion++)
        for (uint32_t region = MUHTARI_REGION_NTSC; region <= MUHTARI_REGION_PAL; region++) {
            alloc_counts counts;
            muhtari_config cfg = alloc_config(&counts);
            counts.check_sizes = 1u;
            muhtari *m = NULL;
            struct load_raw raw = {0};
            CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(muhtari__synth_observe(m, load_raw_event, &raw), MUHTARI_STATUS_OK);
            size_t n = images_bankset(image, 512u, 3u);
            image[67] = 3u; /* independently installed $0450 and $0440 */
            memcpy(image + 128u + 524288u - 4096u, tone, sizeof tone);
            image[128u + 524288u - 4u] = 0u;
            image[128u + 524288u - 3u] = 0xF0u;
            muhtari_media media = media_for(image, n);
            media.expansion = expansion;
            media.region = region;
            media.hsc_mode = MUHTARI_HSC_ON;
            media.port[1] = MUHTARI_PORT_SAVEKEY;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            size_t expected =
                1048576u + 32768u + (expansion == MUHTARI_EXPANSION_OFF ? 0u : 131072u);
            CHECK_EQ_U64(counts.alloc_size, expected);
            CHECK_EQ_U64(m->cart.allocation_bytes, expected);
            CHECK(m->cart.ram == m->cart.rom + 1048576u);
            if (expansion != MUHTARI_EXPANSION_OFF)
                CHECK(m->cart.expansion.ram == m->cart.ram + 32768u);
            muhtari_span original[4];
            for (uint32_t kind = 1u; kind <= 4u; kind++)
                original[kind - 1u] = span_of(m, kind, MUHTARI_STATUS_OK);
            muhtari_battery_info battery = battery_of(m);
            battery.data[battery.bytes - 1u] = 0x69u;
            uint32_t calls = counts.allocs, frees = counts.frees;
            size_t live = counts.live_bytes;
            counts.fail_from = calls + 1u;
            for (uint32_t f = 0u; f < LONG_RUN; f++) {
                if (f != 0u && f % 200u == 0u)
                    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
                /* Gate each installed chip, change every physical RAM page and
                   reopen it. Decode gating cannot deallocate the devices. */
                uint8_t control = expansion == MUHTARI_EXPANSION_XBOARD
                                      ? (uint8_t)(8u | (f & 7u) | ((f & 1u) != 0u ? 16u : 0u))
                                      : (uint8_t)(0x60u | ((f & 1u) != 0u ? 16u : 0u));
                if (expansion != MUHTARI_EXPANSION_OFF) {
                    muhtari__bus_write(m, 0x0470u, control);
                    if (expansion == MUHTARI_EXPANSION_XM) {
                        muhtari__bus_write(m, 0x0470u,
                                           (uint8_t)(control | ((f & 2u) != 0u ? 8u : 0u)));
                        muhtari__bus_write(m, 0x0478u, (uint8_t)f);
                        muhtari__bus_write(m, 0x047Cu, (uint8_t)~f);
                    } else {
                        muhtari__bus_write(m, 0x047Fu, control);
                    }
                    muhtari__bus_write(m, 0x4000u, (uint8_t)f);
                    muhtari__bus_write(m, 0x7FFFu, (uint8_t)~f);
                }
                for (unsigned chip = 0u; chip < 2u; chip++) {
                    uint16_t base = chip == 0u ? 0x0450u : 0x0440u;
                    muhtari__bus_write(m, base, (uint8_t)(7u + (f & 7u)));
                    muhtari__bus_write(m, (uint16_t)(base + 1u), 0xAFu);
                }
                muhtari_input_ex in = {0};
                in.size = (uint32_t)sizeof in;
                in.port[0].buttons = f & 15u;
                in.switches = f % 71u == 0u ? MUHTARI_SWITCH_RESET : 0u;
                CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(muhtari__synth_observe(m, load_raw_event, &raw), MUHTARI_STATUS_OK);
                run(m, NULL);
                for (uint32_t kind = 1u; kind <= 4u; kind++) {
                    muhtari_span span = span_of(m, kind, MUHTARI_STATUS_OK);
                    CHECK(span.data == original[kind - 1u].data);
                    CHECK_EQ_U64(span.bytes, original[kind - 1u].bytes);
                }
                muhtari_battery_info now = battery_of(m);
                CHECK(memcmp(&now, &battery, sizeof now) == 0);
                CHECK_EQ_U64(now.data[now.bytes - 1u], 0x69u);
                muhtari_info info = {0};
                info.size = (uint32_t)sizeof info;
                CHECK_EQ_U64(muhtari_get_info(m, &info), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(info.expansion, expansion);
                muhtari_counters counters = {0};
                counters.size = (uint32_t)sizeof counters;
                CHECK_EQ_U64(muhtari_get_counters(m, &counters), MUHTARI_STATUS_OK);
                CHECK_EQ_U64(counters.frames, f % 200u + 1u);
                muhtari_const_span firmware = {0};
                firmware.size = (uint32_t)sizeof firmware;
                CHECK_EQ_U64(muhtari_get_hsc_rom(m, &firmware), MUHTARI_STATUS_OK);
                CHECK(firmware.data == m->battery.rom);
                CHECK_EQ_U64(firmware.bytes, 4096u);
                CHECK_EQ_U64(counts.allocs, calls);
                CHECK_EQ_U64(counts.frees, frees);
                CHECK_EQ_U64(counts.live_bytes, live);
            }
            CHECK(raw.count != 0u);
            CHECK((raw.audible_sources & (1u << 2u)) != 0u);
            CHECK((raw.audible_sources & (1u << 6u)) != 0u);
            CHECK_EQ_U64(m->synth.pokeys, 2u);
            CHECK(m->pokey[0].cycle != 0u && m->pokey[1].cycle != 0u);
            /* Replacement and destroy must pass the exact recorded physical
               allocation length, not merely a size that happens to free safely. */
            counts.fail_from = 0u;
            media.expansion = MUHTARI_EXPANSION_OFF;
            CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(counts.free_size, expected);
            CHECK_EQ_U64(counts.alloc_size, 1048576u + 32768u);
            muhtari_destroy(m);
            CHECK_EQ_U64(counts.live_bytes, 0u);
            CHECK_EQ_U64(counts.size_errors, 0u);
            CHECK_EQ_U64(counts.allocs, counts.frees);
        }
}

/* The spans are live, stable pointers into the machine's RAM. */
static void test_get_memory_spans(void)
{
    muhtari *m = make();
    muhtari_span expansion = span_of(m, MUHTARI_MEMORY_EXPANSION_RAM, MUHTARI_STATUS_OK);
    CHECK(expansion.data == NULL);
    CHECK_EQ_U64(expansion.bytes, 0u);
    muhtari_span ram = span_of(m, MUHTARI_MEMORY_SYSTEM_RAM, MUHTARI_STATUS_OK);
    CHECK(ram.data != NULL);
    CHECK_EQ_U64(ram.bytes, 4096);
    load_program(m, prog_count, sizeof prog_count);
    run(m, NULL);
    muhtari_span again = span_of(m, MUHTARI_MEMORY_SYSTEM_RAM, MUHTARI_STATUS_OK);
    CHECK(again.data == ram.data);
    CHECK(ram.data[0] != 0u);
    CHECK_EQ_HEX(ram.data[0], muhtari__bus_peek(m, 0x1800u));
    ram.data[0x123] = 0x5Au;
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x1923u), 0x5A);

    muhtari_span riot = span_of(m, MUHTARI_MEMORY_RIOT_RAM, MUHTARI_STATUS_OK);
    CHECK(riot.data != NULL);
    CHECK_EQ_U64(riot.bytes, 128);
    riot.data[5] = 0xA7u;
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x0485u), 0xA7);

    muhtari_span cart_ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK(cart_ram.data == NULL);
    CHECK_EQ_U64(cart_ram.bytes, 0);
    (void)span_of(m, 0u, MUHTARI_STATUS_ERR_ARGUMENT);
    (void)span_of(m, 5u, MUHTARI_STATUS_ERR_ARGUMENT);
    muhtari_span span;
    memset(&span, 0, sizeof span);
    span.size = (uint32_t)sizeof span;
    CHECK_EQ_U64(muhtari_get_memory(NULL, MUHTARI_MEMORY_SYSTEM_RAM, &span),
                 MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_memory(m, MUHTARI_MEMORY_SYSTEM_RAM, NULL),
                 MUHTARI_STATUS_ERR_ARGUMENT);
    span.size = 4u;
    CHECK_EQ_U64(muhtari_get_memory(m, MUHTARI_MEMORY_SYSTEM_RAM, &span),
                 MUHTARI_STATUS_ERR_STRUCT_SIZE);
    CHECK(span.data == NULL);

    for (uint32_t f = 0; f < 3u; f++) {
        run(m, NULL);
    }
    muhtari_span later = span_of(m, MUHTARI_MEMORY_RIOT_RAM, MUHTARI_STATUS_OK);
    CHECK(later.data == riot.data);
    muhtari_destroy(m);
}

static muhtari_counters counters_of(const muhtari *m)
{
    muhtari_counters c;
    memset(&c, 0, sizeof c);
    c.size = (uint32_t)sizeof c;
    CHECK_EQ_U64(muhtari_get_counters(m, &c), MUHTARI_STATUS_OK);
    return c;
}

/* Frames count from the load or power cycle; a frame is a lag frame unless
   the CPU read SWCHA, SWCHB or INPT0-5 in it. A peek and a MARIA fetch of
   $0280 are not CPU reads. */
static void test_counters_frames_and_lag(void)
{
    muhtari *m = make();
    run(m, NULL);
    muhtari_counters c = counters_of(m);
    CHECK_EQ_U64(c.frames, 1);
    CHECK_EQ_U64(c.lag_frames, 1);

    load_program(m, prog_idle, sizeof prog_idle);
    c = counters_of(m);
    CHECK_EQ_U64(c.frames, 0);
    CHECK_EQ_U64(c.lag_frames, 0);
    for (uint32_t f = 0; f < 5u; f++) {
        run(m, NULL);
        (void)muhtari__bus_peek(m, 0x0280u);
        (void)muhtari__bus_peek(m, 0x000Cu);
    }
    c = counters_of(m);
    CHECK_EQ_U64(c.frames, 5);
    CHECK_EQ_U64(c.lag_frames, 5);

    /* MARIA's DMA fetches a graphics byte from $0280: a one-byte object
       whose graphics address is page 2 plus OFFSET 0, low byte $80. */
    static const uint8_t dl[] = {0x80u, 0x1Fu, 0x02u, 0x00u, 0u, 0u, 0u, 0u};
    memcpy(&m->ram[0x1900u - MUHTARI__RAM_BASE], dl, sizeof dl);
    m->maria.dl = 0x1900u;
    m->maria.offset = 0u;
    struct muhtari__line_stats st;
    memset(&st, 0, sizeof st);
    (void)muhtari__maria_dma_line(m, 1000u, 1454u, 300u, &st);
    CHECK_EQ_U64(st.bytes, 1);
    CHECK_EQ_U64(m->ports.input_read, 0);

    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    c = counters_of(m);
    CHECK_EQ_U64(c.frames, 0);
    CHECK_EQ_U64(c.lag_frames, 0);

    load_program(m, prog_swcha, sizeof prog_swcha);
    for (uint32_t f = 0; f < 4u; f++) {
        run(m, NULL);
    }
    c = counters_of(m);
    CHECK_EQ_U64(c.frames, 4);
    CHECK_EQ_U64(c.lag_frames, 0);

    load_program(m, prog_inpt4, sizeof prog_inpt4);
    run(m, NULL);
    run(m, NULL);
    c = counters_of(m);
    CHECK_EQ_U64(c.frames, 2);
    CHECK_EQ_U64(c.lag_frames, 0);

    CHECK_EQ_U64(muhtari_get_counters(NULL, &c), MUHTARI_STATUS_ERR_ARGUMENT);
    CHECK_EQ_U64(muhtari_get_counters(m, NULL), MUHTARI_STATUS_ERR_ARGUMENT);
    muhtari_destroy(m);
}

/* A SuperGame image built in memory: an A78 version 3 header with the cart
   type given over 8 banks of 16 KiB. Each bank starts with its own number;
   the last bank, fixed at $C000, runs program at $C000. */
#define SG_BANKS 8u
#define SG_BODY (SG_BANKS * 16384u)
static uint8_t sg_image[IMAGES_HEADER + SG_BODY];

static void make_sg(uint16_t cart_type, const uint8_t *program, size_t n)
{
    images_header(sg_image, 3u, "SuperGame", SG_BODY, cart_type);
    uint8_t *body = sg_image + IMAGES_HEADER;
    memset(body, 0xEA, SG_BODY); /* NOP */
    for (uint32_t b = 0; b < SG_BANKS; b++) {
        body[b * 16384u] = (uint8_t)b;
    }
    memcpy(body + SG_BODY - 16384u + 1u, program, n);
    body[SG_BODY - 4u] = 0x01u; /* reset vector $C001 */
    body[SG_BODY - 3u] = 0xC0u;
}

/* Increments $4000 forever: the cartridge RAM's first byte. */
static const uint8_t prog_cart_ram[] = {0xEE, 0x00, 0x40, 0x4C, 0x01, 0xC0}; /* INC $4000 */

/* All three retail boards own volatile state. An idle fixed-ROM CPU
   program makes console RESET observable independently of ROM behavior. */
static void retail_lifecycle(void)
{
    static const struct {
        uint16_t type, selector;
        uint32_t bytes, board;
        uint8_t data, selected;
    } boards[] = {{0x0100u, 0xFF85u, 131072u, MUHTARI_BOARD_ACTIVISION, 0u, 5u},
                  {0x0200u, 0x8000u, 65536u, MUHTARI_BOARD_ABSOLUTE, 2u, 1u},
                  {0x0080u, 0x4007u, 32768u, MUHTARI_BOARD_FRACTALUS, 0xA5u, 0u}};
    alloc_counts counts, peer_counts;
    muhtari_config cfg = alloc_config(&counts), peer_cfg = alloc_config(&peer_counts);
    muhtari *m = NULL, *peer = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_create(&peer_cfg, &peer), MUHTARI_STATUS_OK);
    if (m == NULL || peer == NULL) {
        muhtari_destroy(m);
        muhtari_destroy(peer);
        return;
    }
    for (size_t b = 0u; b < sizeof boards / sizeof boards[0]; b++) {
        uint32_t bytes = boards[b].bytes;
        images_a78(sg_image, 3u, bytes, boards[b].type, bytes);
        uint8_t *body = sg_image + IMAGES_HEADER;
        static const uint8_t idle[] = {0x4C, 0x00, 0xE0};
        memcpy(body + bytes - 8192u, idle, sizeof idle);
        images_footer(body, bytes);
        body[bytes - 4u] = 0u;
        body[bytes - 3u] = 0xE0u;
        muhtari_media media = media_for(sg_image, IMAGES_HEADER + bytes);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(muhtari_load(peer, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(m->cart.info.board, boards[b].board);
        CHECK_EQ_U64(m->cart.bank, 0u);
        uint32_t ram_bytes = b == 2u ? 2048u : 0u;
        CHECK_EQ_U64(counts.alloc_size, bytes + ram_bytes);
        muhtari_span ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
        CHECK_EQ_U64(ram.bytes, ram_bytes);
        CHECK((ram.data != NULL) == (ram_bytes != 0u));
        if (ram.data != NULL) {
            CHECK(ram.data == m->cart.rom + bytes);
            for (uint32_t i = 0u; i < ram_bytes; i++) {
                CHECK_EQ_U64(ram.data[i], 0u);
            }
        }
        /* No battery memory kind exists in this API; Fractalus has no
           save-device declaration and only the volatile cart-RAM span. */
        CHECK_EQ_U64(m->cart.info.devices, 0u);
        (void)span_of(m, 5u, MUHTARI_STATUS_ERR_ARGUMENT);
        uint32_t allocations = counts.allocs, frees = counts.frees;
        uint32_t peer_allocations = peer_counts.allocs;
        for (uint32_t cycle = 0u; cycle < 3u; cycle++) {
            muhtari__bus_write(m, boards[b].selector, boards[b].data);
            CHECK_EQ_U64(m->cart.bank, boards[b].selected);
            for (uint32_t i = 0u; i < 512u; i++) {
                if (ram.data != NULL) {
                    /* Exercise distant aliases without any new allocation. */
                    muhtari__bus_write(m, (uint16_t)(0x7000u + i), (uint8_t)(i + cycle));
                } else {
                    (void)muhtari__bus_read(m, (uint16_t)(0x4000u + i));
                }
            }
            if (ram.data != NULL) {
                ram.data[2047] = 0xA5u;
            }
            CHECK_EQ_U64(peer->cart.bank, 0u);
            muhtari_span peer_ram = span_of(peer, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
            for (uint32_t i = 0u; i < peer_ram.bytes; i++) {
                CHECK_EQ_U64(peer_ram.data[i], 0u);
            }
            muhtari_input in = input_of(0u, MUHTARI_SWITCH_RESET);
            CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_OK);
            run(m, NULL); /* fast-boot hand-off to the first VBLANK */
            run(m, NULL); /* queued RESET is now latched */
            run(peer, NULL);
            CHECK_EQ_U64(m->ports.switches, MUHTARI_SWITCH_RESET);
            CHECK_EQ_U64(muhtari__bus_read(m, 0x0282u) & 1u, 0u);
            CHECK_EQ_U64(m->cart.bank, boards[b].selected);
            if (ram.data != NULL) {
                CHECK_EQ_U64(ram.data[2047], 0xA5u);
            }
            CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
            CHECK_EQ_U64(m->cart.bank, 0u);
            muhtari_span after = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
            CHECK(after.data == ram.data);
            CHECK_EQ_U64(after.bytes, ram.bytes);
            for (uint32_t i = 0u; i < after.bytes; i++) {
                CHECK_EQ_U64(after.data[i], 0u);
            }
            CHECK_EQ_U64(counts.allocs, allocations);
            CHECK_EQ_U64(counts.frees, frees);
            CHECK_EQ_U64(peer_counts.allocs, peer_allocations);
            CHECK_EQ_U64(peer_counts.frees, b == 0u ? 0u : (uint32_t)b);
            CHECK_EQ_U64(m->cart.info.ram_size, ram_bytes);
        }
        muhtari__bus_write(m, boards[b].selector, boards[b].data);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(counts.allocs, allocations + 1u);
        CHECK_EQ_U64(counts.frees, frees + 1u);
        CHECK_EQ_U64(m->cart.bank, 0u);
        ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
        for (uint32_t i = 0u; i < ram.bytes; i++) {
            CHECK_EQ_U64(ram.data[i], 0u);
        }
    }
    muhtari_destroy(m);
    muhtari_destroy(peer);
    CHECK_EQ_U64(counts.allocs, counts.frees);
    CHECK_EQ_U64(peer_counts.allocs, peer_counts.frees);
}

/* A SuperGame cartridge is one allocation of its ROM and RAM, freed with
   the same size; a refused SuperGame image allocates nothing. The banks
   follow the board: bank 0 at power-on, the value modulo the bank count,
   the last bank at $C000, the second-to-last at $4000 without RAM; a
   banked-RAM board takes its RAM half from D5, and a linear board with
   RAM maps it at $4000. */
static void test_load_supergame_one_allocation(void)
{
    alloc_counts c;
    muhtari_config cfg = alloc_config(&c);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);

    make_sg(0x4002u, prog_idle, 0u); /* SuperGame with halt-banked RAM: refused */
    muhtari_media media = media_for(sg_image, sizeof sg_image);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
    CHECK_EQ_U64(c.allocs, 1);
    CHECK(m->cart.rom == NULL);

    make_sg(0x0006u, prog_idle, 0u); /* SuperGame with 16 KiB RAM */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(c.allocs, 2);
    CHECK_EQ_U64(c.alloc_size, SG_BODY + 16384u);
    CHECK(m->cart.ram == m->cart.rom + SG_BODY);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4000u), 0x00);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), 0x00);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0xC000u), SG_BANKS - 1u);
    muhtari__bus_write(m, 0x8000u, 3u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), 0x03);
    muhtari__bus_write(m, 0xBFFFu, 0xFFu); /* 255 mod 8 */
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), 0x07);
    muhtari__bus_write(m, 0x7FFFu, 0x5Au);
    CHECK_EQ_HEX(m->cart.ram[0x3FFF], 0x5A);
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), 0x00);
    CHECK_EQ_HEX(m->cart.ram[0x3FFF], 0x00);

    make_sg(0x0002u, prog_idle, 0u); /* plain SuperGame: no RAM */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(c.allocs, 3);
    CHECK_EQ_U64(c.frees, 1);
    CHECK_EQ_U64(c.free_size, SG_BODY + 16384u);
    CHECK_EQ_U64(c.alloc_size, SG_BODY);
    CHECK(m->cart.ram == NULL);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4000u), SG_BANKS - 2u);

    make_sg(0x0022u, prog_idle, 0u); /* SuperGame with banked RAM */
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(c.alloc_size, SG_BODY + 32768u);
    muhtari__bus_write(m, 0x4000u, 0x11u);
    muhtari__bus_write(m, 0x8000u, 0x21u); /* bank 1, RAM half 1 */
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), 0x01);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4000u), 0x00);
    muhtari__bus_write(m, 0x4000u, 0x22u);
    muhtari__bus_write(m, 0x8000u, 0x01u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4000u), 0x11);
    CHECK_EQ_HEX(m->cart.ram[0x4000], 0x22);

    /* RAM without SuperGame is a linear board: here 32 KiB, banks 6 and 7. */
    make_sg(0x0002u, prog_idle, 0u);
    images_header(sg_image, 3u, "Linear RAM", 32768u, 0x0004u);
    memcpy(sg_image + IMAGES_HEADER, sg_image + IMAGES_HEADER + SG_BODY - 32768u, 32768u);
    media = media_for(sg_image, IMAGES_HEADER + 32768u);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(c.alloc_size, 32768u + 16384u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x8000u), SG_BANKS - 2u);
    muhtari__bus_write(m, 0x4001u, 0x77u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4001u), 0x77);

    uint32_t allocs = c.allocs;
    muhtari_destroy(m);
    CHECK_EQ_U64(c.allocs, allocs);
    CHECK_EQ_U64(c.frees, allocs);
    CHECK_EQ_U64(c.free_size, sizeof *m);
    retail_lifecycle();
}

#define CORE_SOUPER_BODY (512u * IMAGES_KIB)
static uint8_t core_souper_image[IMAGES_HEADER + CORE_SOUPER_BODY];

static void make_core_souper(void)
{
    images_header(core_souper_image, 3u, "Souper lifecycle", CORE_SOUPER_BODY, 0x1000u);
    uint8_t *body = core_souper_image + IMAGES_HEADER;
    for (uint32_t bank = 0u; bank < 32u; bank++)
        memset(body + bank * 16384u, (int)(0x40u + bank), 16384u);
    uint8_t *fixed = body + CORE_SOUPER_BODY - 16384u;
    fixed[0] = 0x4Cu; /* JMP $C000, fixed in the final 16 KiB ROM bank. */
    fixed[1] = 0x00u;
    fixed[2] = 0xC0u;
    body[0x10080u] = 0xC1u; /* Character A, selector $21, row/address $A000. */
    body[0x10180u] = 0xC2u; /* Character A, preserved A8/row bit. */
    body[0x21000u] = 0xC3u; /* Character B, selector $42. */
    body[CORE_SOUPER_BODY - 4u] = 0x00u;
    body[CORE_SOUPER_BODY - 3u] = 0xC0u;
}

/* CPU mapping follows the selected independent Souper software profile.
   Direct cartridge calls isolate mapper address behavior; the generated ROM
   diagnostic separately exercises the same accesses through real CPU code. */
static void souper_cpu(void)
{
    muhtari *m = make();
    CHECK(m != NULL);
    if (m == NULL)
        return;
    make_core_souper();
    muhtari_media media = media_for(core_souper_image, sizeof core_souper_image);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    if (m->cart.rom == NULL) {
        muhtari_destroy(m);
        return;
    }

    for (uint32_t page = 0u; page < 8u; page++)
        memset(m->cart.ram + page * 4096u, (int)(0xA0u + page), 4096u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x4000u, 0), 0xA0u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x5FFFu, 0), 0xA1u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x6000u, 0), 0xA2u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x7FFFu, 0), 0xA3u);

    /* Low-three-bit register aliases cover the whole upper 32 KiB. */
    for (uint32_t bank = 0u; bank < 31u; bank++) {
        muhtari__cart_write(m, 0xFFF8u, (uint8_t)bank);
        CHECK_EQ_U64(m->cart.bank, bank);
        CHECK_EQ_U64(muhtari__cart_read(m, 0x8000u, 0), 0x40u + bank);
        CHECK_EQ_U64(muhtari__cart_read(m, 0xBFFFu, 0), 0x40u + bank);
    }
    muhtari__cart_write(m, 0xFFF8u, 0xFFu);
    CHECK_EQ_U64(m->cart.bank, 31u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x8000u, 0), 0x4Cu); /* Final bank holds code. */
    CHECK_EQ_U64(muhtari__cart_read(m, 0xBFFFu, 0), 0x5Fu);
    CHECK_EQ_U64(muhtari__cart_read(m, 0xC010u, 0), 0x5Fu);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x8000u, 0), 0x4Cu); /* Reads do not write. */

    /* Register 3's segment bit and registers 4/5's 4 KiB page selectors are
       separate latches; the fixed lower 8 KiB remains pages zero and one. */
    muhtari__cart_write(m, 0xFFFBu, 0x04u);
    CHECK_EQ_U64(m->cart.souper_mode, 4u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x4000u, 0), 0xA0u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0x5FFFu, 0), 0xA1u);
    for (uint32_t page = 0u; page < 8u; page++) {
        muhtari__cart_write(m, 0xFFFCu, (uint8_t)page);
        muhtari__cart_write(m, 0xFFFDu, (uint8_t)page);
        CHECK_EQ_U64(muhtari__cart_read(m, 0x6000u, 0), 0xA0u + page);
        CHECK_EQ_U64(muhtari__cart_read(m, 0x6FFFu, 0), 0xA0u + page);
        CHECK_EQ_U64(muhtari__cart_read(m, 0x7000u, 0), 0xA0u + page);
        CHECK_EQ_U64(muhtari__cart_read(m, 0x7FFFu, 0), 0xA0u + page);
    }

    /* Character registers retain all eight selector bits, and reads from
       aliased register addresses are ordinary ROM reads. */
    muhtari__cart_write(m, 0xC001u, 0xA5u);
    muhtari__cart_write(m, 0xC002u, 0x5Au);
    CHECK_EQ_U64(m->cart.souper_character_a, 0xA5u);
    CHECK_EQ_U64(m->cart.souper_character_b, 0x5Au);
    CHECK_EQ_U64(muhtari__cart_read(m, 0xC001u, 0), 0x00u);
    CHECK_EQ_U64(m->cart.souper_character_a, 0xA5u);

    /* Low mode bits are independent and high bits are ignored. */
    muhtari__cart_write(m, 0xC003u, 0xFBu);
    CHECK_EQ_U64(m->cart.souper_mode, 3u);
    CHECK_EQ_U64(m->cart.souper_character_a, 0xA5u);
    CHECK_EQ_U64(m->cart.souper_character_b, 0x5Au);
    muhtari__cart_write(m, 0xC006u, 0xFFu);
    muhtari__cart_write(m, 0xC007u, 0xFFu);
    CHECK_EQ_U64(m->cart.souper_mode, 3u);
    CHECK_EQ_U64(m->cart.souper_character_a, 0xA5u);
    CHECK_EQ_U64(m->cart.souper_character_b, 0x5Au);
    CHECK_EQ_U64(m->synth.pokeys, 0u);
    CHECK_EQ_U64(m->synth.ym_installed, 0u);

    /* Character A/B, row bits and the A12 alias change MARIA alone. */
    muhtari__cart_write(m, 0x8001u, 0x21u);
    muhtari__cart_write(m, 0x8002u, 0x42u);
    m->bus.maria_from = 1u;
    m->bus.maria_until = 2u;
    muhtari__cart_write(m, 0x8003u, 2u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0xC000u, 0), 0x4Cu);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xA000u, 1u), 0xC1u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xA100u, 1u), 0xC2u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xA080u, 1u), 0xC3u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xB000u, 1u), 0xC1u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0x9FFFu, 1u), 0x5Fu);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xA000u, 0u), 0x5Fu);

    /* Fetch trapping and character mapping combine with segmented EXRAM;
       only MARIA's upper window changes while the CPU fixed ROM remains. */
    muhtari__cart_write(m, 0x8003u, 7u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xC000u, 1u), 0xA0u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0xE000u, 1u), 0xA7u);
    CHECK_EQ_U64(muhtari__cart_read(m, 0xC000u, 0), 0x4Cu);

    /* Undefined command registers are intentionally inert in this mapper-only
       profile; no audio route is installed or queued. */
    muhtari__cart_write(m, 0xFFFEu, 0xFFu);
    muhtari__cart_write(m, 0xFFFFu, 0xA5u);
    CHECK_EQ_U64(m->cart.info.sound, 0u);
    CHECK_EQ_U64(m->synth.pokeys, 0u);
    CHECK_EQ_U64(m->synth.ym_installed, 0u);
    CHECK_EQ_U64(m->cart.bank, 31u);
    muhtari_destroy(m);
}

/* Souper EXRAM belongs to each loaded cartridge and clears only at cartridge
   power cycle/reload; the console Reset input remains a separate signal. */
static void souper_lifecycle(void)
{
    alloc_counts counts, peer_counts;
    muhtari_config cfg = alloc_config(&counts), peer_cfg = alloc_config(&peer_counts);
    muhtari *m = NULL, *peer = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_create(&peer_cfg, &peer), MUHTARI_STATUS_OK);
    if (m == NULL || peer == NULL) {
        muhtari_destroy(m);
        muhtari_destroy(peer);
        return;
    }

    make_core_souper();
    muhtari_media media = media_for(core_souper_image, sizeof core_souper_image);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_load(peer, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.info.board, MUHTARI_BOARD_SOUPER);
    CHECK_EQ_U64(m->cart.info.ram_size, 32768u);
    CHECK_EQ_U64(counts.alloc_size, CORE_SOUPER_BODY + 32768u);
    CHECK_EQ_U64(peer_counts.alloc_size, CORE_SOUPER_BODY + 32768u);

    muhtari_span ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    muhtari_span peer_ram = span_of(peer, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK(ram.data == m->cart.rom + CORE_SOUPER_BODY);
    CHECK(peer_ram.data == peer->cart.rom + CORE_SOUPER_BODY);
    CHECK_EQ_U64(ram.bytes, 32768u);
    CHECK_EQ_U64(peer_ram.bytes, 32768u);
    CHECK(ram.data != peer_ram.data);
    for (uint32_t i = 0u; i < ram.bytes; i++) {
        CHECK_EQ_U64(ram.data[i], 0u);
        CHECK_EQ_U64(peer_ram.data[i], 0u);
    }

    muhtari__bus_write(m, 0x4000u, 0xA5u);
    muhtari__bus_write(m, 0x7FFFu, 0x5Au);
    ram.data[32767u] = 0x3Cu; /* the initial CPU window covers only 16 KiB */
    muhtari__bus_write(peer, 0x4000u, 0xC3u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x4000u), 0xA5u);
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x7FFFu), 0x5Au);
    CHECK_EQ_HEX(muhtari__bus_peek(peer, 0x4000u), 0xC3u);
    CHECK_EQ_HEX(peer_ram.data[0], 0xC3u);

    muhtari_input in = input_of(0u, MUHTARI_SWITCH_RESET);
    CHECK_EQ_U64(muhtari_set_input(m, &in), MUHTARI_STATUS_OK);
    run(m, NULL); /* fast-boot hand-off to VBLANK */
    run(m, NULL); /* the queued console Reset is latched */
    CHECK_EQ_U64(m->ports.switches, MUHTARI_SWITCH_RESET);
    CHECK_EQ_HEX(ram.data[0], 0xA5u);
    CHECK_EQ_HEX(ram.data[16383u], 0x5Au);
    CHECK_EQ_HEX(ram.data[32767u], 0x3Cu);
    CHECK_EQ_HEX(peer_ram.data[0], 0xC3u);

    uint32_t allocations = counts.allocs;
    uint32_t frees = counts.frees;
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    CHECK(m->cart.ram == ram.data);
    CHECK_EQ_U64(m->cart.bank, 0u);
    for (uint32_t i = 0u; i < ram.bytes; i++) {
        CHECK_EQ_U64(ram.data[i], 0u);
    }
    CHECK_EQ_HEX(peer_ram.data[0], 0xC3u);
    CHECK_EQ_U64(counts.allocs, allocations);
    CHECK_EQ_U64(counts.frees, frees);

    /* Replacing and reloading is a fresh cartridge power-on. */
    size_t linear_bytes = images_linear(cart, 3u, CART_BODY);
    media = media_for(cart, linear_bytes);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    media = media_for(core_souper_image, sizeof core_souper_image);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK_EQ_U64(ram.bytes, 32768u);
    for (uint32_t i = 0u; i < ram.bytes; i++) {
        CHECK_EQ_U64(ram.data[i], 0u);
    }
    CHECK_EQ_HEX(peer_ram.data[0], 0xC3u);

    muhtari_destroy(m);
    muhtari_destroy(peer);
    CHECK_EQ_U64(counts.allocs, counts.frees);
    CHECK_EQ_U64(peer_counts.allocs, peer_counts.frees);
}

/* CART_RAM is the board's 16 KiB at $4000: a live, stable span equal to
   what the CPU reads there. */
static void bankset_memory_lifetime(void)
{
    static uint8_t image[128u + 106496u];
    static uint8_t saved[32768u];
    static muhtari snapshot;
    alloc_counts counts;
    muhtari_config cfg = alloc_config(&counts);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    if (m == NULL)
        return;
    for (uint8_t device = 1u; device <= 3u; device += 2u) {
        size_t n = images_bankset(image, 32u, device);
        muhtari_media media = media_for(image, n);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        muhtari_span span = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
        uint32_t bytes = device == 1u ? 16384u : 32768u;
        CHECK_EQ_U64(span.bytes, bytes);
        for (uint32_t i = 0u; i < bytes; i++)
            CHECK_EQ_U64(span.data[i], 0u);
        memset(span.data, 0x56, bytes);
        span.data[bytes - 1u] = 0xA9u;
        memcpy(saved, span.data, bytes);
        memcpy(&snapshot, m, sizeof snapshot);
        uint32_t allocations = counts.allocs;
        /* Forbidden RAM geometry preserves the complete old machine. */
        n = images_bankset(image, 52u, 3u);
        media = media_for(image, n);
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_INVALID_IMAGE);
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK(memcmp(m, &snapshot, sizeof snapshot) == 0);
        CHECK(memcmp(span.data, saved, bytes) == 0);
        n = images_bankset(image, 52u, 0u);
        media = media_for(image, n);
        media.expansion = MUHTARI_EXPANSION_XM;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK(memcmp(m, &snapshot, sizeof snapshot) == 0);
        media.expansion = MUHTARI_EXPANSION_OFF;
        /* Effective standalone HSC conflicts at $3000; explicit Off removes it. */
        n = images_bankset(image, 52u, 0u);
        media = media_for(image, n);
        media.hsc_mode = MUHTARI_HSC_ON;
        muhtari_status conflict = muhtari_load(m, &media);
        CHECK_EQ_U64(conflict, MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
        if (conflict != MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD) {
            muhtari_destroy(m);
            return;
        }
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK(memcmp(m, &snapshot, sizeof snapshot) == 0);
        CHECK(memcmp(span.data, saved, bytes) == 0);
        image[58] = 1u;
        media.hsc_mode = MUHTARI_HSC_AUTO;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK(memcmp(m, &snapshot, sizeof snapshot) == 0);
        static uint8_t firmware[4096u];
        memset(firmware, 0x5Au, sizeof firmware);
        media.hsc_rom = firmware;
        media.hsc_rom_size = sizeof firmware;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD);
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK(memcmp(m, &snapshot, sizeof snapshot) == 0);
        CHECK(memcmp(span.data, saved, bytes) == 0);
        media.hsc_rom = NULL;
        media.hsc_rom_size = 0u;
        muhtari_span again = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
        CHECK(again.data == span.data);
        CHECK_EQ_U64(again.bytes, bytes);
        CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
        again = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
        CHECK(again.data == span.data);
        CHECK_EQ_U64(again.bytes, bytes);
        for (uint32_t i = 0u; i < bytes; i++)
            CHECK_EQ_U64(span.data[i], 0u);
        CHECK_EQ_U64(m->cart.bank, 0u);
        media.hsc_mode = MUHTARI_HSC_OFF;
        media.expansion = MUHTARI_EXPANSION_XM;
        CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(m->battery.hsc_attached, 0u);
    }
    muhtari_destroy(m);
    CHECK_EQ_U64(counts.allocs, counts.frees);
}

static void test_get_memory_cart_ram(void)
{
    bankset_memory_lifetime();
    muhtari *m = make();
    make_sg(0x0006u, prog_cart_ram, sizeof prog_cart_ram);
    muhtari_media media = media_for(sg_image, sizeof sg_image);
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    muhtari_span ram = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK(ram.data != NULL);
    CHECK_EQ_U64(ram.bytes, 16384);
    run(m, NULL);
    run(m, NULL);
    muhtari_span again = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK(again.data == ram.data);
    CHECK(ram.data[0] != 0u);
    CHECK_EQ_HEX(ram.data[0], muhtari__bus_peek(m, 0x4000u));
    ram.data[0x3FFF] = 0xA5u;
    CHECK_EQ_HEX(muhtari__bus_peek(m, 0x7FFFu), 0xA5);
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    muhtari_span cycled = span_of(m, MUHTARI_MEMORY_CART_RAM, MUHTARI_STATUS_OK);
    CHECK(cycled.data == ram.data);
    CHECK_EQ_U64(cycled.bytes, 16384);
    muhtari_destroy(m);
}

static const struct {
    const char *name;
    void (*run)(void);
} cases[] = {
    {"api.size_tags", test_size_tags},
    {"audio.silence", test_silence},
    {"create.allocator", test_allocator},
    {"frame.pitch_336", test_pitch_336},
    {"frame.validate_first", test_validate_first},
    {"info", test_info},
    {"counters.frames_and_lag", test_counters_frames_and_lag},
    {"get_memory.cart_ram", test_get_memory_cart_ram},
    {"get_memory.spans", test_get_memory_spans},
    {"hsc.tracer", hsc_tracer},
    {"hsc.decode", test_hsc_decode},
    {"hsc.firmware", test_hsc_firmware},
    {"hsc.stub_entries", test_hsc_stub_entries},
    {"hsc.topology", test_hsc_topology},
    {"hsc.sizes", test_hsc_sizes},
    {"battery.deadline", test_battery_deadline},
    {"battery.no_poll", test_battery_no_poll},
    {"battery.reset", test_battery_reset},
    {"load.empty_refused", test_load_empty_refused},
    {"load.invalid_bios", test_load_invalid_bios},
    {"load.keeps_previous", test_load_keeps_previous},
    {"load.supergame_one_allocation", test_load_supergame_one_allocation},
    {"souper.cpu", souper_cpu},
    {"souper.lifecycle", souper_lifecycle},
    {"no_alloc_after_load", test_no_alloc_after_load},
    {"set_input.latched_at_vblank", test_set_input_latched_at_vblank},
    {"set_input.validates", test_set_input_validates},
    {"testcard.all_colours", test_all_colours},
    {"testcard.boundaries", test_boundaries},
    {"testcard.pinned_hash", test_pinned_hash},
    {"testcard.static", test_static},
};

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: muhtari-test-core <case>\n");
        return 2;
    }
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            cases[i].run();
            CHECK_DONE();
        }
    }
    fprintf(stderr, "muhtari-test-core: unknown case %s\n", argv[1]);
    return 2;
}
