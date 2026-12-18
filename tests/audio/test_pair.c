/* The XM expansion with a cartridge POKEY declared at $4000, through the
   public loader and frame path. Every image is generated in memory; the body
   is a built POKEY writer, not random bytes, so PCM differences come only
   from the resolved audio topology. */
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "cartdb.h"
#include "sha1.h"
#include "../alloc.h"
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
static void pair_hash_route(muhtari *m);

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
    /* A fresh machine, so the hash route installs against empty state. */
    muhtari *listed = pair_machine();
    pair_hash_route(listed);
    muhtari_destroy(listed);
}

/* A hash-list entry can be the sole source of the $4000 declaration. */
static void pair_hash_route(muhtari *m)
{
    /* Version 4, audio word 0 and no POKEY bit: only the table names the chip.
       muhtari_load re-identifies with the bundled table, so this identify and
       install seam is the only honest way to exercise a table declaration. */
    size_t size = pair_build(4u, 0x0000u, 1u, 0u);
    struct muhtari__cartdb_key key;
    memset(&key, 0, sizeof key);
    struct muhtari__sha1 sha;
    muhtari__sha1_init(&sha);
    muhtari__sha1_update(&sha, pair_image + IMAGES_HEADER, PAIR_BODY);
    muhtari__sha1_final(&sha, key.sha1);
    struct muhtari__cartdb_entry entry;
    memset(&entry, 0, sizeof entry);
    entry.board = MUHTARI_BOARD_LINEAR;
    entry.sound = MUHTARI_SOUND_POKEY_4000;
    entry.flags = MUHTARI__CARTDB_NTSC;
    entry.parts = 1u;
    muhtari_cart_info listed;
    memset(&listed, 0, sizeof listed);
    listed.size = (uint32_t)sizeof listed;
    CHECK_EQ_U64(
        muhtari__cart_identify(pair_image, size, &key, 1u, &entry, 1u, NULL, 0u, NULL, 0u, &listed),
        MUHTARI_STATUS_OK);
    CHECK_EQ_U64(listed.source, MUHTARI_SOURCE_HASH);
    CHECK((listed.sound & MUHTARI_SOUND_POKEY_4000) != 0u);
    CHECK((listed.devices & MUHTARI_DEVICE_XM) != 0u);
    muhtari_cart_info bundled;
    memset(&bundled, 0, sizeof bundled);
    bundled.size = (uint32_t)sizeof bundled;
    CHECK_EQ_U64(muhtari_probe(pair_image, size, &bundled), MUHTARI_STATUS_OK);
    CHECK((bundled.sound & MUHTARI_SOUND_POKEY_4000) == 0u);
    CHECK_EQ_U64(muhtari__cart_install(m, pair_image, &listed, MUHTARI_EXPANSION_XM),
                 MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    muhtari__bus_write(m, 1u, 7u); /* lock MEN so the store decodes as cart */
    for (unsigned ch = 0u; ch < 4u; ch++)
        muhtari__bus_write(m, (uint16_t)(0x4000u + 2u * ch + 1u), 0x1Fu);
    for (unsigned ch = 0u; ch < 4u; ch++)
        CHECK_EQ_U64(m->synth.raw[2u + ch], 206u);
}

/* The pair is its own machine identity and state size, distinct from the
   expansion-off $4000 machine and the XM-only machine built from the same
   body. Cross-configuration states are refused in both directions. */
static void pair_state(void)
{
    static uint8_t saved_pair[142044u];
    static uint8_t saved_off[142044u];
    static uint8_t reloaded[142044u];
    static uint8_t pair_identity[32u];
    static uint8_t off_identity[32u];
    static uint8_t xm_identity[32u];
    muhtari *pair = pair_machine();
    muhtari *fresh = pair_machine();

    /* The pair with the HSC-off topology the state baseline pins. */
    size_t size = pair_build(3u, 0x0001u, 1u, 0u);
    CHECK_EQ_U64(pair_load(pair, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari__state_payload_size(pair), 141980u);
    CHECK_EQ_U64(muhtari_state_size(pair), 142044u);
    memcpy(pair_identity, pair->state_identity, sizeof pair_identity);
    CHECK_EQ_U64(muhtari_save_state(pair, saved_pair, sizeof saved_pair), MUHTARI_STATUS_OK);

    /* Round-trip onto a fresh pair machine. */
    CHECK_EQ_U64(pair_load(fresh, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_load_state(fresh, saved_pair, 142044u), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_save_state(fresh, reloaded, sizeof reloaded), MUHTARI_STATUS_OK);
    CHECK(memcmp(saved_pair, reloaded, 142044u) == 0);

    /* The expansion-off $4000 machine has a different identity and size. */
    size = pair_build(3u, 0x0001u, 0u, 0u);
    CHECK_EQ_U64(pair_load(pair, size, MUHTARI_EXPANSION_OFF, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_state_size(pair), 10972u);
    memcpy(off_identity, pair->state_identity, sizeof off_identity);
    CHECK(memcmp(pair_identity, off_identity, sizeof pair_identity) != 0);
    CHECK_EQ_U64(muhtari_save_state(pair, saved_off, sizeof saved_off), MUHTARI_STATUS_OK);

    /* The XM-only machine built from the same body has yet another identity. */
    size = pair_build(3u, 0x0000u, 1u, 0u);
    CHECK_EQ_U64(pair_load(pair, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    memcpy(xm_identity, pair->state_identity, sizeof xm_identity);
    CHECK(memcmp(pair_identity, xm_identity, sizeof pair_identity) != 0);

    /* Cross-configuration states refuse each other with the named status. */
    /* An expansion-off state onto the pair machine: sizes differ, so the
       early identity guard names the mismatch. */
    size = pair_build(3u, 0x0001u, 1u, 0u);
    CHECK_EQ_U64(pair_load(pair, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_load_state(pair, saved_off, 10972u), MUHTARI_STATUS_ERR_STATE_MISMATCH);
    CHECK_EQ_U64(muhtari_load_state(fresh, saved_off, 10972u), MUHTARI_STATUS_ERR_STATE_MISMATCH);
    /* A pair state onto the off-4000 machine: the reverse direction. */
    size = pair_build(3u, 0x0001u, 0u, 0u);
    CHECK_EQ_U64(pair_load(pair, size, MUHTARI_EXPANSION_OFF, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(muhtari_load_state(pair, saved_pair, 142044u), MUHTARI_STATUS_ERR_STATE_MISMATCH);

    muhtari_destroy(fresh);
    muhtari_destroy(pair);
}

/* The full refusal matrix on the pair: XBoard + $4000, XM + $0800 and the
   three-chip XM + $4000 + $0440 cell refuse before any allocation, while the
   two accepted topologies still load. */
static void pair_refusals(void)
{
    alloc_counts counts;
    muhtari_config cfg = alloc_config(&counts);
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    int16_t pcm[PAIR_AUDIO];

    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0001u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    uint8_t *rom = m->cart.rom;
    uint32_t allocations = counts.allocs, frees = counts.frees;
    uint64_t ticks = m->bus.ticks;

    static const struct {
        uint16_t type;
        uint32_t expansion;
    } refused[] = {{0x0401u, MUHTARI_EXPANSION_XM},     /* three chips in two slots */
                   {0x0001u, MUHTARI_EXPANSION_XBOARD}, /* XBoard owns no $4000 */
                   {0x8000u, MUHTARI_EXPANSION_XM}};    /* XM owns no $0800 */
    for (unsigned i = 0u; i < sizeof refused / sizeof refused[0]; i++) {
        size_t size = pair_build(3u, refused[i].type, 1u, 0u);
        CHECK_EQ_U64(pair_load(m, size, refused[i].expansion, MUHTARI_HSC_OFF),
                     MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE);
        CHECK_EQ_U64(counts.allocs, allocations);
        CHECK_EQ_U64(counts.frees, frees);
        CHECK(m->cart.rom == rom);
        CHECK_EQ_U64(m->bus.ticks, ticks);
        CHECK_EQ_U64(m->synth.pokeys, 1u);
        /* The refused load left the previous machine running. */
        pair_frame(m, pcm, 0);
        CHECK(m->bus.ticks > ticks);
        ticks = m->bus.ticks;
        rom = m->cart.rom;
    }

    /* XM + $4000 loads as the one primary at $4000. */
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0001u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_U64(counts.allocs, allocations + 1u);
    CHECK_EQ_U64(counts.frees, frees + 1u);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
    CHECK_EQ_U64(m->synth.pokeys, 1u);
    pair_frame(m, pcm, 1);

    /* The $0450 + $0440 pair keeps its accepted topology. */
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0440u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x0450u);
    CHECK_EQ_HEX(m->cart.pokey_at[1], 0x0440u);
    CHECK_EQ_U64(m->synth.pokeys, 2u);
    muhtari_destroy(m);
}

/* IRQ by address: v4 bit 0 names the cartridge chip in slot 0; bit 1 names
   only a $0440 chip, so a pair without one wires nothing. */
static void pair_irq(void)
{
    muhtari *m = pair_machine();
    /* XM + $4000, IRQ bit 0: the cartridge chip requests it. */
    size_t size = pair_build(4u, 0x0000u, 1u, 5u);
    pair_image[69] = 1u;
    CHECK_EQ_U64(pair_load(m, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 1u);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
    muhtari__bus_write(m, 0x4008u, 0x60u); /* timer 1/2 clocking */
    muhtari__bus_write(m, 0x400Eu, 1u);    /* IRQEN timer 1 */
    for (unsigned i = 0u; i < 12u; i++)
        (void)muhtari__bus_read(m, 0x1800u);
    CHECK_EQ_U64(m->bus.irq_level, 1u);

    /* The same image with bit 1 only: pokey_at[1] is 0, so nothing wires. */
    size = pair_build(4u, 0x0000u, 1u, 5u);
    pair_image[69] = 2u;
    CHECK_EQ_U64(pair_load(m, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 2u);
    CHECK_EQ_U64(m->cart.pokey_at[1], 0u);
    muhtari__bus_write(m, 0x4008u, 0x60u);
    muhtari__bus_write(m, 0x400Eu, 1u);
    for (unsigned i = 0u; i < 12u; i++)
        (void)muhtari__bus_read(m, 0x1800u);
    CHECK_EQ_U64(m->bus.irq_level, 0u);

    /* $0450 + $0440 with bit 1: the secondary chip requests it. */
    size = pair_build(4u, 0x0000u, 1u, 3u); /* v4 audio code 3: both POKEYs */
    pair_image[69] = 2u;
    CHECK_EQ_U64(pair_load(m, size, MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(m->cart.irq_mask, 2u);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x0450u);
    CHECK_EQ_HEX(m->cart.pokey_at[1], 0x0440u);
    muhtari__bus_write(m, 0x0448u, 0x60u);
    muhtari__bus_write(m, 0x044Eu, 1u);
    uint8_t primary_irqst = (uint8_t)m->pokey[0].irqst;
    for (unsigned i = 0u; i < 12u; i++)
        (void)muhtari__bus_read(m, 0x1800u);
    CHECK_EQ_U64(m->bus.irq_level, 1u);
    CHECK_EQ_U64(m->pokey[0].irqst, primary_irqst);
    muhtari_destroy(m);
}

/* With an XM RAM window paged over $4000-$7FFF, one store decodes as both
   the cartridge POKEY register and the XM RAM byte, while a CPU read returns
   the RAM byte: the POKEY is write-only beside memory, so the window wins. */
static void pair_paging(void)
{
    muhtari *m = pair_machine();
    CHECK_EQ_U64(
        pair_load(m, pair_build(3u, 0x0001u, 1u, 0u), MUHTARI_EXPANSION_XM, MUHTARI_HSC_OFF),
        MUHTARI_STATUS_OK);
    CHECK_EQ_HEX(m->cart.pokey_at[0], 0x4000u);
    CHECK_EQ_U64(m->pokey[0].channel[0].audf, 0u);
    muhtari__bus_write(m, 0x0470u, 32u); /* enable the $4000-$5FFF XM window */
    CHECK((m->cart.expansion.control & 32u) != 0u);

    muhtari__bus_write(m, 0x4000u, 37u); /* AUDF1 and the XM RAM byte */
    CHECK_EQ_U64(m->pokey[0].channel[0].audf, 37u);
    CHECK_EQ_U64(muhtari__bus_read(m, 0x4000u), 37u);
    CHECK_EQ_U64(muhtari__cart_peek(m, 0x4000u), 37u);
    CHECK_EQ_U64(muhtari__cart_dma_read(m, 0x4000u, m->bus.ticks), 37u);
    muhtari_destroy(m);
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    if (strcmp(argv[1], "acceptance") == 0)
        pair_acceptance();
    else if (strcmp(argv[1], "refusals") == 0)
        pair_refusals();
    else if (strcmp(argv[1], "irq") == 0)
        pair_irq();
    else if (strcmp(argv[1], "paging") == 0)
        pair_paging();
    else if (strcmp(argv[1], "state") == 0)
        pair_state();
    else
        return 2;
    CHECK_DONE();
}
