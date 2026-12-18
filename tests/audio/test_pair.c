/* The XM expansion with a cartridge POKEY declared at $4000, through the
   public loader and frame path. Every image is generated in memory; the body
   is a built POKEY writer, not random bytes, so PCM differences come only
   from the resolved audio topology. */
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "../check.h"
#include "../cart/images.h"

/* A 32 KiB LINEAR body maps to $8000-$FFFF; the program starts there. */
#define PAIR_BODY 32768u
#define PAIR_AUDIO 801u
#define PAIR_ORIGIN 0x8000u

static uint8_t pair_image[IMAGES_HEADER + PAIR_BODY];
static int16_t pcm_pair[PAIR_AUDIO];
static int16_t pcm_om_xm[PAIR_AUDIO];
static int16_t pcm_om_off[PAIR_AUDIO];
static int16_t pcm_decl_off[PAIR_AUDIO];

static void *pair_alloc(void *user, size_t size)
{
    (void)user;
    return malloc(size);
}

static void pair_free(void *user, void *ptr, size_t size)
{
    (void)user;
    (void)size;
    free(ptr);
}

static muhtari *pair_machine(void)
{
    muhtari_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = pair_alloc;
    cfg.allocator.free = pair_free;
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    return m;
}

/* LDA #value; STA addr, the shape map_program uses. */
static void pair_store(uint8_t *p, size_t *n, uint16_t addr, uint8_t value)
{
    p[(*n)++] = 0xA9u;
    p[(*n)++] = value;
    p[(*n)++] = 0x8Du;
    p[(*n)++] = (uint8_t)addr;
    p[(*n)++] = (uint8_t)(addr >> 8);
}

/* A controlled POKEY writer at the declared address: INIT, drain RANDOM,
   running SKCTL, four volume-15 pure tones, IRQEN off, then a fixed loop. */
static void pair_program(uint16_t at)
{
    uint8_t *p = pair_image + IMAGES_HEADER;
    size_t n = 0u;
    pair_store(p, &n, (uint16_t)(at + 15u), 0u); /* INIT */
    for (unsigned i = 0u; i < 5u; i++)
        p[n++] = 0xEAu;                          /* ten clocks drain RANDOM to $FF */
    pair_store(p, &n, (uint16_t)(at + 15u), 3u); /* SKCTL: running */
    pair_store(p, &n, (uint16_t)(at + 8u), 0x40u);
    for (unsigned ch = 0u; ch < 4u; ch++) {
        pair_store(p, &n, (uint16_t)(at + 2u * ch + 1u), 0xAFu); /* AUDC tone */
        pair_store(p, &n, (uint16_t)(at + 2u * ch), (uint8_t)(200u - 20u * ch));
    }
    pair_store(p, &n, (uint16_t)(at + 9u), 0u); /* IRQEN off */
    uint16_t loop = (uint16_t)(PAIR_ORIGIN + n);
    p[n++] = 0x4Cu;
    p[n++] = (uint8_t)loop;
    p[n] = (uint8_t)(loop >> 8);
}

/* One header and body for a variant. The v3 route sets the cart-type POKEY
   bit; the v4 route sets audio code 5. Both keep byte 63 independent. */
static size_t pair_build(uint8_t version, uint16_t cart_type, uint8_t xm, uint8_t audio_code)
{
    images_header(pair_image, version, "Pair", PAIR_BODY, cart_type);
    memset(pair_image + IMAGES_HEADER, 0xEAu, PAIR_BODY);
    pair_image[63] = xm;
    if (version >= 4u) {
        pair_image[64] = 0u; /* mapper 0 */
        pair_image[65] = 0u; /* option 0 */
        pair_image[66] = 0u;
        pair_image[67] = audio_code;
    }
    /* One body for every variant: it drives the declared cartridge $4000
       window, so PCM differences come only from the resolved topology. */
    pair_program(0x4000u);
    images_footer(pair_image + IMAGES_HEADER, PAIR_BODY);
    return IMAGES_HEADER + PAIR_BODY;
}

static muhtari_status pair_load(muhtari *m, size_t size, uint32_t expansion, uint32_t hsc_mode)
{
    muhtari_media media;
    memset(&media, 0, sizeof media);
    media.size = (uint32_t)sizeof media;
    media.image = pair_image;
    media.image_size = size;
    media.region = MUHTARI_REGION_NTSC;
    media.expansion = expansion;
    media.hsc_mode = hsc_mode;
    muhtari_status st = muhtari_load(m, &media);
    if (st == MUHTARI_STATUS_OK)
        muhtari__bus_write(m, 1u, 7u); /* fast boot leaves a locked handoff */
    return st;
}

/* Run one frame into pcm; when audible is set, require non-silent output. */
static uint32_t pair_frame(muhtari *m, int16_t pcm[PAIR_AUDIO], int audible)
{
    muhtari_frame frame;
    memset(&frame, 0, sizeof frame);
    frame.size = (uint32_t)sizeof frame;
    frame.audio = pcm;
    frame.audio_capacity = PAIR_AUDIO;
    CHECK_EQ_U64(muhtari_run_frame(m, &frame), MUHTARI_STATUS_OK);
    if (audible) {
        unsigned nonzero = 0u;
        for (uint32_t i = 0u; i < frame.audio_count; i++)
            nonzero += pcm[i] != 0;
        CHECK(nonzero != 0u);
    }
    return frame.audio_count;
}

static void pair_audio(muhtari *m, int16_t pcm[PAIR_AUDIO], int audible, uint32_t *count)
{
    for (unsigned f = 0u; f < 3u; f++)
        *count = pair_frame(m, pcm, audible != 0 && f == 2u);
}

/* The pair loads through the v3 and v4 routes with a $4000 primary, one
   active chip and no $0450 chip, then the raw sources, the gate and the
   three omission controls follow from the same generated body. */
static void pair_acceptance(void)
{
    static const struct {
        uint8_t version;
        uint16_t cart_type;
        uint8_t xm;
        uint8_t audio;
    } routes[] = {{3u, 0x0001u, 1u, 0u}, {4u, 0x0000u, 1u, 5u}};
    muhtari *m = pair_machine();

    for (unsigned r = 0u; r < 2u; r++) {
        size_t size =
            pair_build(routes[r].version, routes[r].cart_type, routes[r].xm, routes[r].audio);
        muhtari_cart_info info;
        memset(&info, 0, sizeof info);
        info.size = (uint32_t)sizeof info;
        CHECK_EQ_U64(muhtari_probe(pair_image, size, &info), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(info.sound, MUHTARI_SOUND_POKEY_4000);
        CHECK((info.devices & MUHTARI_DEVICE_XM) != 0u);
        muhtari_status st = pair_load(m, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_ON);
        if (st != MUHTARI_STATUS_OK)
            printf("pair.acceptance: XM + $4000 load status %d\n", (int)st);
        CHECK_EQ_U64(st, MUHTARI_STATUS_OK);
        if (m->loaded == 0u)
            continue;
        CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
        CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
        CHECK_EQ_U64(m->synth.pokeys, 1u);
        CHECK_EQ_U64(m->synth.secondary, 0u);
        CHECK(m->cart.expansion.ram != NULL);
        muhtari_battery_info battery;
        memset(&battery, 0, sizeof battery);
        battery.size = (uint32_t)sizeof battery;
        CHECK_EQ_U64(muhtari_get_battery(m, &battery), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(battery.hsc_attached, 1u);
    }

    /* The pair on the v3 route: a $4000 write drives sources 2-5 only. */
    uint32_t count_pair = 0u;
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0001u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    pair_audio(m, pcm_pair, 1, &count_pair);
    CHECK_EQ_U64(m->synth.clipped_samples, 0u);
    CHECK(m->synth.pre_clip_peak <= 29203u);
    for (unsigned ch = 0u; ch < 4u; ch++)
        muhtari__bus_write(m, (uint16_t)(0x4000u + 2u * ch + 1u), 0x1Fu);
    for (unsigned ch = 0u; ch < 4u; ch++)
        CHECK_EQ_U64(m->synth.raw[2u + ch], 206u);
    for (unsigned ch = 0u; ch < 4u; ch++)
        CHECK_EQ_U64(m->synth.raw[6u + ch], 0u);
    /* Opening the $0470 gate must not move the cartridge chip. */
    muhtari__bus_write(m, 0x0470u, 16u);
    muhtari__bus_write(m, 0x0450u, 37u);
    CHECK(m->pokey[0].channel[0].audf != 37u);
    muhtari__bus_write(m, 0x4000u, 37u);
    CHECK_EQ_U64(m->pokey[0].channel[0].audf, 37u);

    /* Chip omitted, expansion XM: slot 0 is the implicit gated $0450 chip. */
    uint32_t count_om_xm = 0u;
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0000u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x0450u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    pair_audio(m, pcm_om_xm, 0, &count_om_xm);
    CHECK_EQ_U64(count_pair, count_om_xm);
    CHECK(memcmp(pcm_pair, pcm_om_xm, count_pair * sizeof(int16_t)) != 0);
    /* Bit 4 clear gates the store: no register and no raw source moves. */
    muhtari__bus_write(m, 0x0450u, 37u);
    CHECK_EQ_U64(m->pokey[0].channel[0].audf, 0u);
    for (unsigned source = 2u; source < 6u; source++)
        CHECK_EQ_U64(m->synth.raw[source], 0u);
    /* Bit 4 set decodes the same store: the gate is address-based. */
    muhtari__bus_write(m, 0x0470u, 16u);
    muhtari__bus_write(m, 0x0450u, 37u);
    CHECK_EQ_U64(m->pokey[0].channel[0].audf, 37u);
    muhtari__bus_write(m, 0x0451u, 0x1Fu);
    CHECK_EQ_U64(m->synth.raw[2], 206u);

    /* Chip omitted, expansion off: still differs from the pair. */
    uint32_t count_om_off = 0u;
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0000u, 0u, 0u), MUHTARI_EXPANSION_OFF, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.pokey_at[0], 0u);
    CHECK_EQ_U64(m->synth.pokeys, 0u);
    pair_audio(m, pcm_om_off, 0, &count_om_off);
    CHECK_EQ_U64(count_pair, count_om_off);
    CHECK(memcmp(pcm_pair, pcm_om_off, count_pair * sizeof(int16_t)) != 0);

    /* Declared $4000 with expansion off is the same one cartridge chip, so
       its PCM is byte-identical to the pair (one active-chip model). */
    uint32_t count_decl_off = 0u;
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0001u, 0u, 0u), MUHTARI_EXPANSION_OFF, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    pair_audio(m, pcm_decl_off, 1, &count_decl_off);
    CHECK_EQ_U64(count_pair, count_decl_off);
    CHECK(memcmp(pcm_pair, pcm_decl_off, count_pair * sizeof(int16_t)) == 0);

    muhtari_destroy(m);
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    if (strcmp(argv[1], "acceptance") == 0)
        pair_acceptance();
    else
        return 2;
    CHECK_DONE();
}
