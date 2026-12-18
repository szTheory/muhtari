/* Versioned regression evidence over actual built sample cartridges.
   Documentary chip and spectral tests establish meaning independently. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "../../runner/sha256.h"
#include "../check.h"

static uint8_t video[2][MUHTARI__WIDTH * MUHTARI__HEIGHT_NTSC];

static void *allocate(void *u, size_t n)
{
    (void)u;
    return malloc(n);
}
static void release(void *u, void *p, size_t n)
{
    (void)u;
    (void)n;
    free(p);
}
static muhtari *make(const uint8_t *rom, size_t size, muhtari__audio_observer callback, void *user)
{
    muhtari_config c = {0};
    c.size = sizeof c;
    c.allocator.alloc = allocate;
    c.allocator.free = release;
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&c, &m), 0);
    CHECK_EQ_U64(muhtari__synth_observe(m, callback, user), 0);
    muhtari_media d = {0};
    d.size = sizeof d;
    d.image = rom;
    d.image_size = size;
    CHECK_EQ_U64(muhtari_load(m, &d), 0);
    return m;
}
struct trace {
    muhtari__sha256 hash;
    uint64_t count, tick;
    uint8_t source;
};
static void raw(void *user, uint64_t tick, uint8_t source, uint16_t level)
{
    struct trace *t = user;
    CHECK(level <= 15u && source < 10u);
    if (t->count != 0u) {
        CHECK(tick >= t->tick);
        if (tick == t->tick)
            CHECK(source >= t->source);
    }
    t->tick = tick;
    t->source = source;
    t->count++;
    uint8_t b[11];
    for (unsigned j = 0; j < 8u; j++)
        b[j] = (uint8_t)(tick >> (8u * j));
    b[8] = source;
    b[9] = (uint8_t)level;
    b[10] = (uint8_t)(level >> 8);
    muhtari__sha256_update(&t->hash, b, sizeof b);
}
static void finish(muhtari__sha256 *h, char hex[65])
{
    uint8_t d[32];
    muhtari__sha256_final(h, d);
    muhtari__sha256_hex(d, hex);
}
static int valid_pin(const char *got, const char *pin)
{
    return strcmp(got, pin) == 0;
}
/* Integer square root without floating point, for the RMS bound. */
static uint64_t pin_isqrt(uint64_t v)
{
    uint64_t r = 0, bit = (uint64_t)1u << 62;
    while (bit > v)
        bit >>= 2;
    while (bit != 0u) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}
static void audio_peak_rms(const int16_t *samples, size_t count, uint64_t *peak, uint64_t *rms)
{
    uint64_t p = 0, sum_squares = 0;
    for (size_t i = 0; i < count; i++) {
        int32_t v = samples[i];
        uint64_t abs = (uint64_t)(v < 0 ? -v : v);
        if (abs > p)
            p = abs;
        sum_squares += (uint64_t)(int64_t)v * (uint64_t)(int64_t)v;
    }
    *peak = p;
    *rms = count != 0u ? pin_isqrt(sum_squares / count) : 0;
}
/* Returns 1 when the buffer is unclipped and non-silent; on failure writes a
   name-bearing reason into why so a broken sample fails by its own name. */
static int audio_bounds(const char *name, uint64_t peak, uint64_t rms, uint64_t peak_max,
                        uint64_t rms_min, char *why, size_t cap)
{
    if (peak > peak_max) {
        snprintf(why, cap, "%s: clipped (peak %llu > %llu)", name, (unsigned long long)peak,
                 (unsigned long long)peak_max);
        return 0;
    }
    if (rms < rms_min) {
        snprintf(why, cap, "%s: silent (rms %llu < %llu)", name, (unsigned long long)rms,
                 (unsigned long long)rms_min);
        return 0;
    }
    return 1;
}
static int parse_u64(const char *s, uint64_t *out)
{
    uint64_t v = 0;
    if (*s == '\0')
        return 0;
    for (; *s != '\0'; s++) {
        if (*s < '0' || *s > '9')
            return 0;
        v = v * 10u + (uint64_t)(*s - '0');
        if (v > 1000000000000ull)
            return 0;
    }
    *out = v;
    return 1;
}
int main(int argc, char **argv)
{
    if (argc != 5 || (strcmp(argv[1], "--check") != 0 && strcmp(argv[1], "--measure") != 0))
        return 2;
    int measure = strcmp(argv[1], "--measure") == 0;
    /* Check mode parses the pin row; measure mode ignores its placeholder. */
    if (!measure && strlen(argv[4]) >= 512u) {
        fprintf(stderr, "%s: audio pin row too long\n", argv[3]);
        return 1;
    }
    FILE *f = fopen(argv[2], "rb");
    if (f == NULL)
        return 1;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 1;
    }
    long length = ftell(f);
    if (length <= 0 || length > 1048704) {
        fclose(f);
        return 1;
    }
    rewind(f);
    uint8_t *rom = malloc((size_t)length);
    if (rom == NULL) {
        fclose(f);
        return 1;
    }
    size_t size = fread(rom, 1, (size_t)length, f);
    int close_rc = fclose(f);
    if (size != (size_t)length || close_rc != 0) {
        free(rom);
        return 1;
    }
    struct trace t;
    memset(&t, 0, sizeof t);
    muhtari__sha256_init(&t.hash);
    muhtari *m = make(rom, size, raw, &t), *off = make(rom, size, NULL, NULL),
            *discard = make(rom, size, NULL, NULL);
    free(rom);
    muhtari__sha256 pcm;
    muhtari__sha256_init(&pcm);
    uint64_t samples = 0, nonzero = 0, peak = 0, sum_squares = 0;
    int16_t first[54];
    for (unsigned frame = 0; frame < 600u; frame++) {
        int16_t audio[3][801];
        uint32_t count = 0;
        for (unsigned k = 0; k < 3u; k++) {
            muhtari *instance = k == 0u ? m : k == 1u ? off : discard;
            muhtari_input in = {0};
            in.size = sizeof in;
            in.buttons[0] = frame < 60u ? MUHTARI_BUTTON_1 | MUHTARI_BUTTON_2 : 0u;
            CHECK_EQ_U64(muhtari_set_input(instance, &in), 0);
            muhtari_frame io = {0};
            io.size = sizeof io;
            if (k < 2u) {
                io.video = video[k];
                io.video_pitch = MUHTARI__WIDTH;
            }
            if (k != 2u || (frame & 1u) != 0u) {
                io.audio = audio[k];
                io.audio_capacity = 801;
            }
            CHECK_EQ_U64(muhtari_run_frame(instance, &io), 0);
            if (k == 0u)
                count = io.audio_count;
            else
                CHECK_EQ_U64(io.audio_count, count);
        }
        CHECK(memcmp(audio[0], audio[1], count * sizeof(int16_t)) == 0);
        CHECK(memcmp(video[0], video[1], sizeof video[0]) == 0);
        if ((frame & 1u) != 0u)
            CHECK(memcmp(audio[0], audio[2], count * sizeof(int16_t)) == 0);
        CHECK(memcmp(&m->synth, &off->synth, sizeof m->synth) == 0);
        CHECK(memcmp(&m->synth, &discard->synth, sizeof m->synth) == 0);
        CHECK_EQ_U64(m->synth.clipped_samples, 0);
        CHECK(m->synth.pre_clip_peak <= 29204u);
        if (frame == 0u) {
            CHECK_EQ_U64(count, 54);
            memcpy(first, audio[0], sizeof first);
        }
        for (uint32_t j = 0; j < count; j++) {
            int32_t v = audio[0][j];
            uint64_t abs = (uint64_t)(v < 0 ? -v : v);
            if (abs > peak)
                peak = abs;
            sum_squares += (uint64_t)(int64_t)v * (uint64_t)(int64_t)v;
            nonzero += v != 0;
            uint16_t bits = (uint16_t)audio[0][j];
            uint8_t b[2] = {(uint8_t)bits, (uint8_t)(bits >> 8)};
            muhtari__sha256_update(&pcm, b, 2);
        }
        samples += count;
    }
    CHECK(nonzero > 0u && t.count > 0u);
    CHECK(peak <= 29204u);
    char rh[65], ph[65];
    finish(&t.hash, rh);
    finish(&pcm, ph);
    muhtari_versions v = {0};
    v.size = sizeof v;
    CHECK_EQ_U64(muhtari_get_versions(&v), 0);
    uint64_t rms = samples != 0u ? pin_isqrt(sum_squares / samples) : 0;
    char row[400];
    snprintf(row, sizeof row, "%s 600 %llu 48000/1 %u exact-q23-16x64-dc20 %s %s", argv[3],
             (unsigned long long)samples, v.behaviour_revision, rh, ph);
    /* A judge that ignores either pin or identity must fail these controls. */
    CHECK(!valid_pin(row, "wrong"));
    char bad[400];
    memcpy(bad, row, strlen(row) + 1u);
    bad[strlen(bad) - 1u] = bad[strlen(bad) - 1u] == '0' ? '1' : '0';
    CHECK(!valid_pin(row, bad));
    char why[200];
    why[0] = '\0';
    if (!measure) {
        char pinrow[512];
        memcpy(pinrow, argv[4], strlen(argv[4]) + 1u);
        char *tok[10];
        size_t ntok = 0;
        for (char *p = strtok(pinrow, " \t"); p != NULL; p = strtok(NULL, " \t")) {
            if (ntok < 10u)
                tok[ntok] = p;
            ntok++;
        }
        uint64_t peak_max = 0, rms_min = 0;
        if (ntok != 10u || !parse_u64(tok[8], &peak_max) || !parse_u64(tok[9], &rms_min)) {
            fprintf(stderr,
                    "%s: malformed audio pin row: expected ten fields with decimal bounds\n",
                    argv[3]);
            return 1;
        }
        char expected[400];
        snprintf(expected, sizeof expected, "%s %s %s %s %s %s %s %s", tok[0], tok[1], tok[2],
                 tok[3], tok[4], tok[5], tok[6], tok[7]);
        CHECK(valid_pin(row, expected));
        int bounded = audio_bounds(argv[3], peak, rms, peak_max, rms_min, why, sizeof why);
        if (!bounded)
            fprintf(stderr, "%s\n", why);
        CHECK(bounded);
    }
    /* Silent and clipped buffers must each fail the same bounds by sample name. */
    int16_t silent[64] = {0}, clipped[64];
    for (size_t i = 0; i < 64u; i++)
        clipped[i] = (int16_t)32767;
    uint64_t control_peak = 0, control_rms = 0;
    audio_peak_rms(silent, 64u, &control_peak, &control_rms);
    CHECK(!audio_bounds(argv[3], control_peak, control_rms, 29204u, 1u, why, sizeof why));
    CHECK(strstr(why, argv[3]) != NULL && strstr(why, "silent") != NULL);
    audio_peak_rms(clipped, 64u, &control_peak, &control_rms);
    CHECK(!audio_bounds(argv[3], control_peak, control_rms, 29204u, 1u, why, sizeof why));
    CHECK(strstr(why, argv[3]) != NULL && strstr(why, "clipped") != NULL);
    if (measure)
        printf("%s 29204 %llu\n", row, (unsigned long long)rms);
    else
        printf("audio_transitions_sha256 %s\naudio_pcm_sha256 %s\naudio_frames 600\naudio_samples "
               "%llu\naudio_rate 48000/1\naudio_behaviour_revision %u\naudio_synthesis "
               "exact-q23-16x64-dc20\n",
               rh, ph, (unsigned long long)samples, v.behaviour_revision);
    uint64_t raw_count = t.count, pre_peak = m->synth.pre_clip_peak;
    /* Power cycle resets raw/carry/fraction history but retains the host tap. */
    CHECK_EQ_U64(muhtari_power_cycle(m), 0);
    CHECK(m->observer == raw);
    memset(&t, 0, sizeof t);
    muhtari__sha256_init(&t.hash);
    muhtari_input in = {0};
    in.size = sizeof in;
    in.buttons[0] = MUHTARI_BUTTON_1 | MUHTARI_BUTTON_2;
    CHECK_EQ_U64(muhtari_set_input(m, &in), 0);
    int16_t reset[801];
    muhtari_frame io = {0};
    io.size = sizeof io;
    io.audio = reset;
    io.audio_capacity = 801;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), 0);
    CHECK_EQ_U64(io.audio_count, 54);
    CHECK(memcmp(reset, first, sizeof first) == 0);
    fprintf(stderr, "%s raw=%llu peak=%llu pre_clip=%llu clips=%llu\n", argv[3],
            (unsigned long long)raw_count, (unsigned long long)peak, (unsigned long long)pre_peak,
            (unsigned long long)m->synth.clipped_samples);
    muhtari_destroy(m);
    muhtari_destroy(off);
    muhtari_destroy(discard);
    CHECK_DONE();
}
