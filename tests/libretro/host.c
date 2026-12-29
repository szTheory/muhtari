/* Loads the built libretro module at run time and calls it in the order a
 * frontend such as RetroArch does.
 *
 *   muhtari-test-libretro-host <module> xrgb8888|rgb565
 *   muhtari-test-libretro-host <module> <case> <file>...
 *
 * xrgb8888 and rgb565 run the test card with no content and compare every
 * frame received with the library's own frame through the same palette.
 * Pixels are read as native-endian integers, so a swapped channel order, 555
 * for 565, or a swapped byte order fails here. In rgb565 mode the host
 * registers no batch audio callback, so the single-sample path runs.
 *
 * The other cases load content the way a frontend does and drive the
 * RetroPad. The input cartridge (tests/input/test_input.c) stores what it
 * reads from SWCHA, SWCHB and INPT0-INPT5 each frame in a ring in system
 * RAM, which the host reads back through retro_get_memory_data. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../check.h"
#include "../cart/images.h"
#include "../../src/internal.h"
#include "libretro.h"
#include "muhtari.h"
#include "palette.h"
#include "sha256.h"

#define W 320u
#define H 242u
#define RUNS 3u
/* Match the conservative state-format ceiling; bound allocations on 32-bit hosts. */
#define TEST_STATE_MAX_BYTES 307932u

/* a == b as doubles, printed with every digit. */
#define CHECK_EQ_DBL(a, b)                                                                         \
    do {                                                                                           \
        double check_a_ = (double)(a);                                                             \
        double check_b_ = (double)(b);                                                             \
        if (check_a_ != check_b_) {                                                                \
            fprintf(stderr, "%s:%d: %s == %s failed: %.17g != %.17g\n", __FILE__, __LINE__, #a,    \
                    #b, check_a_, check_b_);                                                       \
            check_failures++;                                                                      \
        }                                                                                          \
    } while (0)

/* ---- module loading ---- */

#ifdef _WIN32
static HMODULE module;
static int module_open(const char *path)
{
    module = LoadLibraryA(path);
    return module != NULL;
}
static void *module_sym(const char *name)
{
    FARPROC f = GetProcAddress(module, name);
    void *p = NULL;
    memcpy(&p, &f, sizeof p);
    return p;
}
static void module_close(void)
{
    FreeLibrary(module);
}
#else
static void *module;
static int module_open(const char *path)
{
    module = dlopen(path, RTLD_NOW);
    if (module == NULL) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
    }
    return module != NULL;
}
static void *module_sym(const char *name)
{
    return dlsym(module, name);
}
static void module_close(void)
{
    (void)dlclose(module);
}
#endif

/* The 25 entry points, typed as libretro.h declares them (L7511-7840). */
static void(RETRO_CALLCONV *p_set_environment)(retro_environment_t);
static void(RETRO_CALLCONV *p_set_video_refresh)(retro_video_refresh_t);
static void(RETRO_CALLCONV *p_set_audio_sample)(retro_audio_sample_t);
static void(RETRO_CALLCONV *p_set_audio_sample_batch)(retro_audio_sample_batch_t);
static void(RETRO_CALLCONV *p_set_input_poll)(retro_input_poll_t);
static void(RETRO_CALLCONV *p_set_input_state)(retro_input_state_t);
static void(RETRO_CALLCONV *p_init)(void);
static void(RETRO_CALLCONV *p_deinit)(void);
static unsigned(RETRO_CALLCONV *p_api_version)(void);
static void(RETRO_CALLCONV *p_get_system_info)(struct retro_system_info *);
static void(RETRO_CALLCONV *p_get_system_av_info)(struct retro_system_av_info *);
static void(RETRO_CALLCONV *p_set_controller_port_device)(unsigned, unsigned);
static void(RETRO_CALLCONV *p_reset)(void);
static void(RETRO_CALLCONV *p_run)(void);
static size_t(RETRO_CALLCONV *p_serialize_size)(void);
static bool(RETRO_CALLCONV *p_serialize)(void *, size_t);
static bool(RETRO_CALLCONV *p_unserialize)(const void *, size_t);
static void(RETRO_CALLCONV *p_cheat_reset)(void);
static void(RETRO_CALLCONV *p_cheat_set)(unsigned, bool, const char *);
static bool(RETRO_CALLCONV *p_load_game)(const struct retro_game_info *);
static bool(RETRO_CALLCONV *p_load_game_special)(unsigned, const struct retro_game_info *, size_t);
static void(RETRO_CALLCONV *p_unload_game)(void);
static unsigned(RETRO_CALLCONV *p_get_region)(void);
static void *(RETRO_CALLCONV *p_get_memory_data)(unsigned);
static size_t(RETRO_CALLCONV *p_get_memory_size)(unsigned);

static int missing = 0;

/* ISO C has no conversion from void * to a function pointer, so the
   address is copied byte for byte. */
#define RESOLVE(var, name)                                                                         \
    do {                                                                                           \
        void *p_ = module_sym(name);                                                               \
        if (p_ == NULL) {                                                                          \
            fprintf(stderr, "missing symbol %s\n", name);                                          \
            missing++;                                                                             \
        } else {                                                                                   \
            memcpy(&(var), &p_, sizeof(var));                                                      \
        }                                                                                          \
    } while (0)

static void resolve_all(void)
{
    RESOLVE(p_set_environment, "retro_set_environment");
    RESOLVE(p_set_video_refresh, "retro_set_video_refresh");
    RESOLVE(p_set_audio_sample, "retro_set_audio_sample");
    RESOLVE(p_set_audio_sample_batch, "retro_set_audio_sample_batch");
    RESOLVE(p_set_input_poll, "retro_set_input_poll");
    RESOLVE(p_set_input_state, "retro_set_input_state");
    RESOLVE(p_init, "retro_init");
    RESOLVE(p_deinit, "retro_deinit");
    RESOLVE(p_api_version, "retro_api_version");
    RESOLVE(p_get_system_info, "retro_get_system_info");
    RESOLVE(p_get_system_av_info, "retro_get_system_av_info");
    RESOLVE(p_set_controller_port_device, "retro_set_controller_port_device");
    RESOLVE(p_reset, "retro_reset");
    RESOLVE(p_run, "retro_run");
    RESOLVE(p_serialize_size, "retro_serialize_size");
    RESOLVE(p_serialize, "retro_serialize");
    RESOLVE(p_unserialize, "retro_unserialize");
    RESOLVE(p_cheat_reset, "retro_cheat_reset");
    RESOLVE(p_cheat_set, "retro_cheat_set");
    RESOLVE(p_load_game, "retro_load_game");
    RESOLVE(p_load_game_special, "retro_load_game_special");
    RESOLVE(p_unload_game, "retro_unload_game");
    RESOLVE(p_get_region, "retro_get_region");
    RESOLVE(p_get_memory_data, "retro_get_memory_data");
    RESOLVE(p_get_memory_size, "retro_get_memory_size");
}

/* ---- frontend callbacks: record what the core does ---- */

static int rgb565; /* the mode: 0 xrgb8888, 1 rgb565 */
static int no_game_calls, no_game_value;
static int pixel_format_calls, av_update_calls;
static enum retro_pixel_format pixel_format = RETRO_PIXEL_FORMAT_0RGB1555;
static int video_calls, video_null;
static unsigned video_width, video_height;
static size_t video_pitch;
static unsigned char frame[W * 292u * 4u];
static size_t sample_frames;
static int sample_nonzero;
static int batch_calls;
static size_t batch_frames;
static int batch_nonzero;
static uint32_t pad[2]; /* the RetroPad buttons held, bit n for id n */
static int16_t mouse[2][11];
static unsigned mouse_queries[2][11], poll_calls;
static int16_t gun[2][17];
static unsigned gun_queries[2][17];
static int16_t analog[2][2][2];
static unsigned analog_queries[2][2][2], pad_queries[2][16];
static char log_text[4096];
static size_t log_used;
static const uint8_t *(*test_native)(void);
static void (*test_observe)(muhtari__audio_observer, void *);
static muhtari__sha256 raw_library, raw_module;
static uint64_t raw_library_count, raw_module_count;

static void raw_sample(void *user, uint64_t tick, uint8_t source, uint16_t raw)
{
    uint8_t bytes[11];
    for (unsigned i = 0u; i < 8u; i++)
        bytes[i] = (uint8_t)(tick >> (8u * i));
    bytes[8] = source;
    bytes[9] = (uint8_t)raw;
    bytes[10] = (uint8_t)(raw >> 8);
    muhtari__sha256_update((muhtari__sha256 *)user, bytes, sizeof bytes);
    if (user == &raw_library)
        raw_library_count++;
    else
        raw_module_count++;
}

/* What the core told the frontend through the environment. */
static const struct retro_controller_info *controller_info;
static int input_descriptors; /* entries before the terminator, -1 if unset */
static const struct retro_input_descriptor *input_list;
static const struct retro_memory_map *memory_map;
static int achievements = -1;
static char message[256];
static unsigned message_calls;
static unsigned options_version = 2u; /* what GET_CORE_OPTIONS_VERSION answers */
static bool savestate_context_available;
static enum retro_savestate_context savestate_context = RETRO_SAVESTATE_CONTEXT_NORMAL;
static const char *option_keys[16]; /* the keys the core declared */
static int option_set_with;         /* 2 for SET_CORE_OPTIONS_V2, 1 for v1 */
static const char *system_dir;

/* The frontend's option values, changed by the cases. */
static struct {
    const char *key;
    const char *value;
} vars[] = {
    {"muhtari_boot", "fast"},          {"muhtari_palette", "auto"},
    {"muhtari_left_difficulty", "B"},  {"muhtari_right_difficulty", "B"},
    {"muhtari_hsc", "auto"},           {"muhtari_battery_port1", "auto"},
    {"muhtari_battery_port2", "auto"}, {"muhtari_region", "auto"},
    {"muhtari_expansion", "auto"},
};
static bool vars_updated;

static void set_var(const char *key, const char *value)
{
    size_t i;
    for (i = 0; i < sizeof vars / sizeof vars[0]; i++) {
        if (strcmp(vars[i].key, key) == 0) {
            vars[i].value = value;
        }
    }
    vars_updated = true;
}

/* Keeps every log line, and prints it. */
static void RETRO_CALLCONV host_log(enum retro_log_level level, const char *fmt, ...)
{
    va_list ap;
    int n;
    (void)level;
    va_start(ap, fmt);
    n = vsnprintf(log_text + log_used, sizeof log_text - log_used, fmt, ap);
    va_end(ap);
    if (n > 0) {
        fputs(log_text + log_used, stderr);
        log_used += (size_t)n < sizeof log_text - log_used ? (size_t)n : 0u;
    }
}

static void expansion_values(const char *default_value,
                             const struct retro_core_option_value *values)
{
    static const char *const expected[] = {"auto", "off", "xboard", "xm"};
    CHECK(strcmp(default_value, "auto") == 0);
    for (unsigned i = 0u; i < 4u; i++)
        CHECK(values[i].value != NULL && strcmp(values[i].value, expected[i]) == 0);
    CHECK(values[4].value == NULL);
}

static bool RETRO_CALLCONV env(unsigned cmd, void *data)
{
    if (cmd == RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO || cmd == RETRO_ENVIRONMENT_SET_GEOMETRY) {
        av_update_calls++;
        CHECK(0); /* Reload uses the frontend's after-load AV query. */
        return false;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_LOG_INTERFACE) {
        ((struct retro_log_callback *)data)->log = host_log;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CONTROLLER_INFO) {
        controller_info = (const struct retro_controller_info *)data;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS) {
        input_list = (const struct retro_input_descriptor *)data;
        for (input_descriptors = 0; input_list[input_descriptors].description != NULL;) {
            input_descriptors++;
        }
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_MEMORY_MAPS) {
        memory_map = (const struct retro_memory_map *)data;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_SUPPORT_ACHIEVEMENTS) {
        achievements = *(const bool *)data ? 1 : 0;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_MESSAGE) {
        message_calls++;
        snprintf(message, sizeof message, "%s", ((const struct retro_message *)data)->msg);
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY) {
        *(const char **)data = system_dir;
        return system_dir != NULL;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        *(unsigned *)data = options_version;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT) {
        if (!savestate_context_available)
            return false;
        *(enum retro_savestate_context *)data = savestate_context;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2 && options_version >= 2u) {
        const struct retro_core_option_v2_definition *d =
            ((const struct retro_core_options_v2 *)data)->definitions;
        int k;
        for (k = 0; k < 15 && d[k].key != NULL; k++) {
            option_keys[k] = d[k].key;
            if (strcmp(d[k].key, "muhtari_expansion") == 0)
                expansion_values(d[k].default_value, d[k].values);
            if (strcmp(d[k].key, "muhtari_region") == 0 ||
                strcmp(d[k].key, "muhtari_palette") == 0) {
                CHECK(strcmp(d[k].default_value, "auto") == 0);
                CHECK(strcmp(d[k].values[0].value, "auto") == 0);
                CHECK(strcmp(d[k].values[1].value, "ntsc") == 0);
                CHECK(strcmp(d[k].values[2].value, "pal") == 0);
                CHECK(d[k].values[3].value == NULL);
            }
        }
        option_set_with = 2;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS && options_version >= 1u) {
        const struct retro_core_option_definition *d =
            (const struct retro_core_option_definition *)data;
        int k;
        for (k = 0; k < 15 && d[k].key != NULL; k++) {
            option_keys[k] = d[k].key;
            if (strcmp(d[k].key, "muhtari_expansion") == 0)
                expansion_values(d[k].default_value, d[k].values);
            if (strcmp(d[k].key, "muhtari_region") == 0 ||
                strcmp(d[k].key, "muhtari_palette") == 0) {
                CHECK(strcmp(d[k].default_value, "auto") == 0);
                CHECK(strcmp(d[k].values[0].value, "auto") == 0);
                CHECK(strcmp(d[k].values[1].value, "ntsc") == 0);
                CHECK(strcmp(d[k].values[2].value, "pal") == 0);
                CHECK(d[k].values[3].value == NULL);
            }
        }
        option_set_with = 1;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_VARIABLE) {
        struct retro_variable *v = (struct retro_variable *)data;
        size_t i;
        for (i = 0; i < sizeof vars / sizeof vars[0]; i++) {
            if (strcmp(vars[i].key, v->key) == 0) {
                v->value = vars[i].value;
                return true;
            }
        }
        v->value = NULL;
        return false;
    }
    if (cmd == RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE) {
        *(bool *)data = vars_updated;
        vars_updated = false;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME) {
        no_game_calls++;
        no_game_value = *(const bool *)data ? 1 : 0;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT) {
        pixel_format_calls++;
        pixel_format = *(const enum retro_pixel_format *)data;
        return true;
    }
    return false;
}

/* Keeps the rows of the last frame, packed, in the module's own byte order. */
static void RETRO_CALLCONV video(const void *data, unsigned width, unsigned height, size_t pitch)
{
    size_t row = (size_t)W * (rgb565 ? 2u : 4u);
    unsigned y;
    video_calls++;
    video_width = width;
    video_height = height;
    video_pitch = pitch;
    if (data == NULL) {
        video_null++;
        return;
    }
    if (width != W || height > 292u || pitch < row) {
        return;
    }
    for (y = 0; y < height; y++) {
        memcpy(&frame[y * row], (const unsigned char *)data + y * pitch, row);
    }
}

#define FNV_BASIS 14695981039346656037u

/* FNV-1a, continuing h. */
static uint64_t fnv1a(uint64_t h, const void *data, size_t bytes)
{
    const unsigned char *p = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < bytes; i++) {
        h = (h ^ p[i]) * 1099511628211u;
    }
    return h;
}

/* Of the batch samples since it was last set to FNV_BASIS. */
static uint64_t batch_hash;
static int checking_audio;
static int16_t expected_audio[962];
static uint32_t expected_count, audio_position;
static void check_audio_sample(int16_t left, int16_t right)
{
    if (!checking_audio)
        return;
    CHECK(audio_position < expected_count);
    if (audio_position < expected_count)
        CHECK_EQ_U64(left, expected_audio[audio_position]);
    CHECK_EQ_U64(left, right);
    audio_position++;
}

static void RETRO_CALLCONV sample(int16_t left, int16_t right)
{
    check_audio_sample(left, right);
    sample_frames++;
    if (left != 0 || right != 0) {
        sample_nonzero++;
    }
}

static size_t RETRO_CALLCONV batch(const int16_t *data, size_t frames)
{
    size_t i;
    batch_calls++;
    batch_frames += frames;
    batch_hash = fnv1a(batch_hash, data, frames * 2u * sizeof data[0]);
    for (size_t n = 0; n < frames; n++)
        check_audio_sample(data[2u * n], data[2u * n + 1u]);
    for (i = 0; i < frames * 2u; i++) {
        if (data[i] != 0) {
            batch_nonzero++;
        }
    }
    return frames;
}

static void RETRO_CALLCONV on_poll(void)
{
    poll_calls++;
}

static int16_t RETRO_CALLCONV input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    if (port < 2u && device == RETRO_DEVICE_ANALOG && index < 2u && id < 2u) {
        analog_queries[port][index][id]++;
        return analog[port][index][id];
    }
    if (port < 2u && device == RETRO_DEVICE_LIGHTGUN && index == 0u && id < 17u) {
        gun_queries[port][id]++;
        return gun[port][id];
    }
    if (port < 2u && device == RETRO_DEVICE_MOUSE && index == 0u && id < 11u) {
        mouse_queries[port][id]++;
        return mouse[port][id];
    }
    if (port > 1u || (device & RETRO_DEVICE_MASK) != RETRO_DEVICE_JOYPAD || index != 0u ||
        id > 15u) {
        return 0;
    }
    CHECK_EQ_U64(device, RETRO_DEVICE_JOYPAD);
    pad_queries[port][id]++;
    return (int16_t)((pad[port] >> id) & 1u);
}

/* got must equal want; prints both. */
static void check_string(const char *what, const char *got, const char *want)
{
    if (got == NULL || strcmp(got, want) != 0) {
        fprintf(stderr, "%s: got \"%s\", expected \"%s\"\n", what, got != NULL ? got : "(null)",
                want);
        check_failures++;
    }
}

/* ---- the library's own frame, the expected image ---- */

static void *host_alloc(void *user, size_t size)
{
    (void)user;
    return malloc(size);
}

static void host_free(void *user, void *ptr, size_t size)
{
    (void)user;
    (void)size;
    free(ptr);
}

/* Compares the captured frame with the palette of each native byte, read as
   a native-endian uint32_t, or uint16_t in rgb565 mode. Prints the first
   mismatch. */
static void compare_region_frame(const uint8_t *native, unsigned height, uint32_t palette)
{
    uint32_t i, mismatches = 0;
    for (i = 0; i < W * height; i++) {
        uint32_t want, got;
        if (rgb565) {
            uint16_t px;
            memcpy(&px, &frame[2u * i], sizeof px);
            got = px;
            uint32_t rgb = muhtari__palette_rgb_region(native[i], palette);
            want = ((rgb >> 8) & 0xF800u) | ((rgb >> 5) & 0x07E0u) | ((rgb >> 3) & 0x1Fu);
        } else {
            memcpy(&got, &frame[4u * i], sizeof got);
            want = muhtari__palette_rgb_region(native[i], palette);
        }
        if (got != want) {
            if (mismatches == 0) {
                fprintf(stderr, "first mismatch at (%u,%u): got 0x%08x, expected 0x%08x\n",
                        (unsigned)(i % W), (unsigned)(i / W), (unsigned)got, (unsigned)want);
            }
            mismatches++;
        }
    }
    CHECK_EQ_U64(mismatches, 0);
}

/* One actual module frame versus an independent library instance. Missing
   callbacks must advance the same emulation, so the following frame still
   agrees. Mode0 batch-only,1 sample-only,2 both (batch wins),3 neither. */
static void session_frame(muhtari *m, unsigned height, uint32_t palette, unsigned mode)
{
    static struct {
        uint8_t before[16];
        uint8_t native[W * 292u];
        uint8_t after[16];
    } guarded;
    memset(&guarded, 0xA5, sizeof guarded);
    muhtari_frame io = {0};
    io.size = (uint32_t)sizeof io;
    io.video = guarded.native;
    io.video_pitch = W;
    io.audio = expected_audio;
    io.audio_capacity = 962u;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    checking_audio = 1;
    expected_count = io.audio_count;
    audio_position = 0u;
    video_calls = batch_calls = 0;
    batch_frames = sample_frames = 0u;
    p_set_audio_sample(mode == 1u || mode == 2u ? sample : NULL);
    p_set_audio_sample_batch(mode == 0u || mode == 2u ? batch : NULL);
    p_set_video_refresh(mode == 3u ? NULL : video);
    p_run();
    checking_audio = 0;
    CHECK_EQ_U64(audio_position, mode == 3u ? 0u : io.audio_count);
    CHECK_EQ_U64(batch_calls, mode == 0u || mode == 2u ? 1u : 0u);
    CHECK_EQ_U64(sample_frames, mode == 1u ? io.audio_count : 0u);
    CHECK_EQ_U64(video_calls, mode == 3u ? 0u : 1u);
    if (test_native != NULL) {
        CHECK(test_native() != NULL);
        if (test_native() != NULL)
            CHECK(memcmp(test_native(), guarded.native, W * height) == 0);
        uint8_t library_digest[32], module_digest[32];
        muhtari__sha256 library_hash = raw_library, module_hash = raw_module;
        muhtari__sha256_final(&library_hash, library_digest);
        muhtari__sha256_final(&module_hash, module_digest);
        CHECK(memcmp(library_digest, module_digest, sizeof library_digest) == 0);
        CHECK_EQ_U64(raw_library_count, raw_module_count);
    }
    if (mode != 3u) {
        CHECK_EQ_U64(video_height, height);
        CHECK_EQ_U64(video_width, W);
        CHECK_EQ_U64(video_pitch, W * (rgb565 ? 2u : 4u));
        compare_region_frame(guarded.native, height, palette);
    }
    for (unsigned i = 0u; i < 16u; i++) {
        CHECK_EQ_U64(guarded.before[i], 0xA5u);
        CHECK_EQ_U64(guarded.after[i], 0xA5u);
    }
    for (unsigned i = W * height; i < sizeof guarded.native; i++)
        CHECK_EQ_U64(guarded.native[i], 0xA5u);
}

static void session_av(unsigned region)
{
    struct retro_system_av_info av = {0};
    p_get_system_av_info(&av);
    bool pal = region == RETRO_REGION_PAL;
    CHECK_EQ_U64(p_get_region(), region);
    CHECK_EQ_U64(av.geometry.base_width, 320u);
    CHECK_EQ_U64(av.geometry.base_height, pal ? 292u : 242u);
    CHECK_EQ_U64(av.geometry.max_width, 320u);
    CHECK_EQ_U64(av.geometry.max_height, 293u);
    CHECK_EQ_DBL(av.timing.sample_rate, 48000.0);
    CHECK_EQ_DBL(av.timing.fps, pal ? 3546894.0 / 71051.0 : 39375000.0 / 656711.0);
    CHECK_EQ_DBL(av.geometry.aspect_ratio,
                 pal ? (float)(147500000.0 / 129461631.0) : (float)(960.0 / 847.0));
}

static void card(void)
{
    struct retro_system_info sys;
    struct retro_system_av_info av;
    struct retro_game_info dummy;
    static const unsigned char dummy_bytes[16] = {0};
    static uint8_t native[W * 292u];
    static int16_t audio[801];
    char version[32];
    muhtari_versions v;
    muhtari_config cfg;
    muhtari_frame io;
    muhtari *m = NULL;
    unsigned run;

    memset(&cfg, 0, sizeof cfg);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = host_alloc;
    cfg.allocator.free = host_free;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    /* Extra one-time executions may load the existing testdb module. Shipped
       modules deliberately export neither private observation seam. */
    void *native_symbol = module_sym("muhtari__libretro_native");
    void *observe_symbol = module_sym("muhtari__libretro_observe");
    memcpy(&test_native, &native_symbol, sizeof test_native);
    memcpy(&test_observe, &observe_symbol, sizeof test_observe);
    CHECK((test_native == NULL) == (test_observe == NULL));
    muhtari__sha256_init(&raw_library);
    muhtari__sha256_init(&raw_module);
    if (test_observe != NULL) {
        test_observe(raw_sample, &raw_module);
        CHECK_EQ_U64(muhtari__synth_observe(m, raw_sample, &raw_library), MUHTARI_STATUS_OK);
    }
    memset(&v, 0, sizeof v);
    v.size = (uint32_t)sizeof v;
    CHECK_EQ_U64(muhtari_get_versions(&v), MUHTARI_STATUS_OK);
    snprintf(version, sizeof version, "%u.%u.%u", (unsigned)v.library_major,
             (unsigned)v.library_minor, (unsigned)v.library_patch);

    CHECK_EQ_U64(p_api_version(), RETRO_API_VERSION);

    p_set_environment(env);
    CHECK_EQ_U64(no_game_calls, 1);
    CHECK_EQ_U64(no_game_value, 1);

    p_init();

    memset(&sys, 0, sizeof sys);
    p_get_system_info(&sys);
    check_string("library_name", sys.library_name, "muhtari");
    check_string("library_version", sys.library_version, version);
    CHECK_EQ_U64(sys.need_fullpath, 0);

    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(rgb565 ? NULL : batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);

    /* Bytes that are no cartridge image are refused, and set no pixel
       format. */
    memset(&dummy, 0, sizeof dummy);
    dummy.data = dummy_bytes;
    dummy.size = sizeof dummy_bytes;
    log_used = 0u;
    log_text[0] = '\0';
    CHECK_EQ_U64(p_load_game(&dummy), 0);
    CHECK_EQ_U64(pixel_format_calls, 0);
    CHECK(strstr(log_text, "Atari 2600") == NULL);

    /* An Atari 2600 image is refused too, and the log says which machine. */
    static uint8_t image_2600[4096];
    dummy.data = image_2600;
    dummy.size = images_2600(image_2600, (uint32_t)sizeof image_2600);
    log_used = 0u;
    log_text[0] = '\0';
    CHECK_EQ_U64(p_load_game(&dummy), 0);
    CHECK_EQ_U64(pixel_format_calls, 0);
    CHECK(strstr(log_text, "muhtari: content refused: unsupported: Atari 2600\n") != NULL);

    /* No content: the pixel format is set before load returns (L861-865). */
    CHECK_EQ_U64(p_load_game(NULL), 1);
    CHECK_EQ_U64(pixel_format_calls, 1);
    CHECK_EQ_U64(pixel_format, rgb565 ? RETRO_PIXEL_FORMAT_RGB565 : RETRO_PIXEL_FORMAT_XRGB8888);

    memset(&av, 0, sizeof av);
    p_get_system_av_info(&av);
    CHECK_EQ_U64(av.geometry.base_width, 320);
    CHECK_EQ_U64(av.geometry.base_height, 242);
    CHECK_EQ_U64(av.geometry.max_width, 320);
    CHECK_EQ_U64(av.geometry.max_height, 293);
    CHECK_EQ_DBL(av.geometry.aspect_ratio, (float)(960.0 / 847.0));
    CHECK_EQ_DBL(av.timing.fps, 39375000.0 / 656711.0);
    CHECK_EQ_DBL(av.timing.sample_rate, 48000.0);

    for (run = 0; run < RUNS; run++) {
        memset(&io, 0, sizeof io);
        io.size = (uint32_t)sizeof io;
        io.video = native;
        io.video_pitch = W;
        io.audio = audio;
        io.audio_capacity = 801u;
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);

        video_calls = 0;
        video_null = 0;
        batch_calls = 0;
        batch_frames = 0;
        sample_frames = 0;
        memset(frame, 0, sizeof frame);
        p_run();
        CHECK_EQ_U64(video_calls, 1);
        CHECK_EQ_U64(video_null, 0);
        CHECK_EQ_U64(video_width, W);
        CHECK_EQ_U64(video_height, H);
        CHECK_EQ_U64(video_pitch, W * (rgb565 ? 2u : 4u));
        compare_region_frame(native, H, MUHTARI_REGION_NTSC);
        /* 800 or 801 stereo frames, as many as the library wrote, through
           the one path this mode allows. */
        if (io.audio_count != 800u && io.audio_count != 801u) {
            fprintf(stderr, "library audio_count %u, expected 800 or 801\n",
                    (unsigned)io.audio_count);
            check_failures++;
        }
        CHECK_EQ_U64(batch_calls, rgb565 ? 0u : 1u);
        CHECK_EQ_U64(batch_frames, rgb565 ? 0u : io.audio_count);
        CHECK_EQ_U64(sample_frames, rgb565 ? io.audio_count : 0u);
    }
    CHECK_EQ_U64(batch_nonzero, 0);
    CHECK_EQ_U64(sample_nonzero, 0);

    /* The test card contains all256 native colours. Explicit PAL presentation
       must convert every colour while emulation remains the NTSC test card. */
    set_var("muhtari_palette", "pal");
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    p_run();
    compare_region_frame(native, H, MUHTARI_REGION_PAL);
    bool seen[256] = {false};
    for (unsigned px = 0u; px < W * H; px++)
        seen[native[px]] = true;
    for (unsigned colour = 0u; colour < 256u; colour++)
        CHECK(seen[colour]);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    set_var("muhtari_palette", "auto");

    /* Automatic PAL uses the actual loaded module and both audio callback
       paths. The owned program sets BACKGRND and a nonzero TIA tone. */
    static uint8_t pal[128u + 4096u];
    images_header(pal, 3u, "Owned PAL", 4096u, 0u);
    pal[57] = 1u;
    memset(pal + 128u, 0xEA, 4096u);
    static const uint8_t program[] = {0xA9u, 0x07u, 0x85u, 0x01u, /* lock7800 decode */
                                      0xA9u, 0x00u, 0x85u, 0x3Cu, /* DMA off */
                                      0xA9u, 0x46u, 0x85u, 0x20u, /* BACKGRND */
                                      0xA9u, 0x04u, 0x85u, 0x15u, /* AUDC0 */
                                      0xA9u, 0x03u, 0x85u, 0x17u, /* AUDF0 */
                                      0xA9u, 0x0Fu, 0x85u, 0x19u, /* AUDV0 */
                                      0x4Cu, 0x18u, 0xF0u};
    memcpy(pal + 128u, program, sizeof program);
    images_footer(pal + 128u, 4096u);
    struct retro_game_info game = {0};
    game.data = pal;
    game.size = sizeof pal;
    muhtari_media media = {0};
    media.size = (uint32_t)sizeof media;
    media.image = pal;
    media.image_size = sizeof pal;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(p_load_game(&game), 1u);
    p_get_system_av_info(&av);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_PAL);
    CHECK_EQ_U64(av.geometry.base_height, 292u);
    CHECK_EQ_U64(av.geometry.max_height, 293u);
    CHECK_EQ_DBL(av.timing.fps, 3546894.0 / 71051.0);
    CHECK_EQ_DBL(av.geometry.aspect_ratio, (float)(147500000.0 / 129461631.0));
    CHECK(av.timing.fps > 49.9203 && av.timing.fps < 49.9205);
    CHECK(av.geometry.aspect_ratio > 1.13933f && av.geometry.aspect_ratio < 1.13934f);
    CHECK_EQ_DBL(av.timing.sample_rate, 48000.0);
    static const uint32_t pal_samples[] = {960u, 962u, 961u};
    checking_audio = 1;
    unsigned audible = 0u;
    for (unsigned f = 0u; f < 5u; f++) {
        uint32_t palette = f == 3u ? MUHTARI_REGION_NTSC : MUHTARI_REGION_PAL;
        set_var("muhtari_palette", f == 3u ? "ntsc" : f == 4u ? "pal" : "auto");
        io.video = native;
        io.audio = expected_audio;
        io.audio_capacity = 962u;
        CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
        expected_count = io.audio_count;
        for (uint32_t i = 0u; i < io.audio_count; i++)
            audible += expected_audio[i] != 0;
        audio_position = 0u;
        memset(frame, 0xA5, sizeof frame);
        video_calls = 0;
        batch_frames = sample_frames = 0u;
        p_run();
        CHECK_EQ_U64(video_calls, 1u);
        CHECK_EQ_U64(video_height, 292u);
        CHECK_EQ_U64(video_width, 320u);
        CHECK_EQ_U64(video_pitch, 320u * (rgb565 ? 2u : 4u));
        if (f < 3u)
            CHECK_EQ_U64(io.audio_count, pal_samples[f]);
        CHECK_EQ_U64(batch_frames, rgb565 ? 0u : io.audio_count);
        CHECK_EQ_U64(sample_frames, rgb565 ? io.audio_count : 0u);
        CHECK_EQ_U64(audio_position, io.audio_count);
        compare_region_frame(native, 292u, palette);
        for (uint32_t px = 0u; px < 93440u; px++) {
            uint32_t got = 0u;
            if (rgb565) {
                uint16_t value;
                memcpy(&value, frame + px * 2u, 2u);
                got = value;
            } else {
                memcpy(&got, frame + px * 4u, 4u);
            }
            /* Warm PAL index46 is B0,57,46 (approved palette oracle).
               Its independent RGB565 truncation is B2A8. */
            if (native[px] != 0x46u) {
                CHECK_EQ_U64(native[px], 0x46u);
                break;
            }
            if (f != 3u && got != (rgb565 ? 0xB2A8u : 0xB05746u)) {
                CHECK_EQ_HEX(got, rgb565 ? 0xB2A8u : 0xB05746u);
                break;
            }
        }
    }
    checking_audio = 0;
    CHECK(audible > 0u);
    set_var("muhtari_palette", "auto");
    CHECK_EQ_U64(av_update_calls, 0u);
    p_unload_game();
    if (test_native != NULL)
        CHECK(test_native() == NULL);
    p_get_system_av_info(&av);
    CHECK_EQ_U64(p_get_region(), RETRO_REGION_NTSC);
    CHECK_EQ_U64(av.geometry.base_height, 242u);
    CHECK_EQ_DBL(av.timing.fps, 39375000.0 / 656711.0);
    CHECK_EQ_U64(p_load_game(&dummy), 0u);
    p_get_system_av_info(&av);
    CHECK_EQ_U64(av.geometry.base_height, 242u);
    CHECK_EQ_U64(p_load_game(NULL), 1u);
    p_run();
    CHECK_EQ_U64(video_height, 242u);

    /* Same module: NTSC card -> NTSC cart -> override PAL -> rejected load ->
       NTSC fallback -> PAL -> unload -> NTSC card -> NTSC cart. */
    pal[57] = 0u;
    CHECK(p_load_game(&game));
    session_av(RETRO_REGION_NTSC);
    set_var("muhtari_region", "pal");
    CHECK(p_load_game(&game));
    session_av(RETRO_REGION_PAL);
    media.region = MUHTARI_REGION_PAL;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    for (unsigned mode = 0u; mode < 4u; mode++)
        session_frame(m, 292u, MUHTARI_REGION_PAL, mode);
    set_var("muhtari_region", "ntsc");
    session_frame(m, 292u, MUHTARI_REGION_PAL, 2u);
    session_av(RETRO_REGION_PAL);
    p_reset();
    CHECK_EQ_U64(muhtari_power_cycle(m), MUHTARI_STATUS_OK);
    session_av(RETRO_REGION_PAL);
    session_frame(m, 292u, MUHTARI_REGION_PAL, 1u);
    /* Reload alone applies the option, including a reverse metadata override. */
    pal[57] = 1u;
    CHECK(p_load_game(&game));
    media.region = MUHTARI_REGION_NTSC;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    session_av(RETRO_REGION_NTSC);
    session_frame(m, 242u, MUHTARI_REGION_NTSC, 0u);
    set_var("muhtari_region", "auto");
    CHECK(p_load_game(&game));
    session_av(RETRO_REGION_PAL);
    CHECK(!p_load_game(&dummy));
    session_av(RETRO_REGION_NTSC);
    CHECK(p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SYSTEM_RAM), 0u);
    video_calls = 0;
    p_run();
    p_reset();
    CHECK_EQ_U64(video_calls, 0u);
    CHECK(p_load_game(&game));
    p_unload_game();
    session_av(RETRO_REGION_NTSC);
    /* A pending PAL option cannot retime the content-free test card. */
    set_var("muhtari_region", "pal");
    set_var("muhtari_palette", NULL);
    CHECK(p_load_game(NULL));
    session_av(RETRO_REGION_NTSC);
    muhtari_destroy(m);
    m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    if (test_observe != NULL)
        CHECK_EQ_U64(muhtari__synth_observe(m, raw_sample, &raw_library), MUHTARI_STATUS_OK);
    session_frame(m, 242u, MUHTARI_REGION_NTSC, 2u);
    set_var("muhtari_region", "unknown");
    set_var("muhtari_palette", "unknown");
    pal[57] = 0u;
    CHECK(p_load_game(&game));
    session_av(RETRO_REGION_NTSC);
    media.region = 0u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    session_frame(m, 242u, MUHTARI_REGION_NTSC, 2u);

    /* Deinit releases PAL caches and every callback; reinit needs fresh setters. */
    pal[57] = 1u;
    set_var("muhtari_region", NULL);
    CHECK(p_load_game(&game));
    p_deinit();
    if (test_native != NULL)
        CHECK(test_native() == NULL);
    session_av(RETRO_REGION_NTSC);
    CHECK(!p_load_game(&game));
    p_set_environment(env);
    p_init();
    CHECK(p_load_game(&game));
    session_av(RETRO_REGION_PAL);
    video_calls = batch_calls = 0;
    batch_frames = sample_frames = 0u;
    p_run();
    CHECK_EQ_U64(video_calls, 0u);
    CHECK_EQ_U64(batch_calls, 0u);
    CHECK_EQ_U64(sample_frames, 0u);
    media.region = 0u;
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    muhtari_frame advance = {0};
    advance.size = (uint32_t)sizeof advance;
    CHECK_EQ_U64(muhtari_run_frame(m, &advance), MUHTARI_STATUS_OK);
    session_frame(m, 292u, MUHTARI_REGION_PAL, 2u);
    CHECK_EQ_U64(av_update_calls, 0u);
    set_var("muhtari_region", "auto");
    set_var("muhtari_palette", "auto");

    p_unload_game();
    p_deinit();
    if (test_observe != NULL) {
        CHECK(raw_library_count > 0u);
        test_observe(NULL, NULL);
    }
    muhtari_destroy(m);
}

/* ---- content cases ---- */

/* Where the input cartridge keeps the offset of the entry last written, as
   an index into system RAM ($2041), and the order of an entry's bytes
   (tests/input/test_input.c). */
#define LAST_ENTRY 0x0841u
enum { E_SWCHA, E_SWCHB, E_INPT0, E_INPT1, E_INPT2, E_INPT3, E_INPT4, E_INPT5 };

static unsigned char *files[3];
static size_t file_sizes[3];

/* Reads path into files[slot]; 0 on failure. */
static int read_file(const char *path, int slot)
{
    FILE *f = fopen(path, "rb");
    long n;
    if (f == NULL || fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "cannot read %s\n", path);
        if (f != NULL) {
            (void)fclose(f);
        }
        return 0;
    }
    files[slot] = (unsigned char *)malloc((size_t)n);
    file_sizes[slot] = (size_t)n;
    if (files[slot] == NULL || fread(files[slot], 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "cannot read %s\n", path);
        (void)fclose(f);
        return 0;
    }
    (void)fclose(f);
    return 1;
}

/* Starts the core as a frontend does and loads files[slot]. */
static void start(int slot)
{
    struct retro_game_info game;
    memset(&game, 0, sizeof game);
    game.data = files[slot];
    game.size = file_sizes[slot];
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    CHECK_EQ_U64(p_load_game(&game), 1);
}

static void stop(void)
{
    p_unload_game();
    p_deinit();
}

static void run_frames(unsigned n)
{
    while (n-- > 0u) {
        p_run();
    }
}

/* The entry the cartridge wrote last, read through the memory interface. */
static const uint8_t *last_entry(void)
{
    static const uint8_t none[8] = {0};
    const uint8_t *ram = (const uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SYSTEM_RAM), 4096u);
    if (ram == NULL) {
        check_failures++;
        return none;
    }
    return ram + ram[LAST_ENTRY];
}

/* Holds the buttons in mask on port for three frames, then releases them for
   three, and returns the entry the cartridge read while they were held. */
static void press(unsigned port, uint32_t mask, uint8_t got[8])
{
    pad[port] = mask;
    run_frames(3u);
    memcpy(got, last_entry(), 8u);
    pad[port] = 0u;
    run_frames(3u);
}

#define BIT(id) (1u << RETRO_DEVICE_ID_JOYPAD_##id)
#define HI 0x80u /* TIA drives D7 alone of INPT0-INPT5 */

static void adapter_write(uint8_t *code, size_t *n, uint16_t addr, uint8_t value)
{
    code[(*n)++] = 0xA9u;
    code[(*n)++] = value;
    code[(*n)++] = 0x8Du;
    code[(*n)++] = (uint8_t)addr;
    code[(*n)++] = (uint8_t)(addr >> 8);
}

static void adapter_read(uint8_t *code, size_t *n, uint16_t addr, uint8_t mask, unsigned slot)
{
    code[(*n)++] = 0xADu;
    code[(*n)++] = (uint8_t)addr;
    code[(*n)++] = (uint8_t)(addr >> 8);
    code[(*n)++] = 0x29u;
    code[(*n)++] = mask;
    code[(*n)++] = 0x8Du;
    code[(*n)++] = (uint8_t)slot;
    code[(*n)++] = 0x18u;
}

/* Owned CPU scans, independently ordered from controllers.md. The program
   repeats so host presses reach actual register observations after VBLANK. */
static void adapter_controls(void)
{
    static const unsigned ids[2][12] = {
        {BIT(B), BIT(Y), BIT(SELECT), BIT(START), BIT(UP), BIT(DOWN), BIT(LEFT), BIT(RIGHT), BIT(A),
         BIT(X), BIT(L), BIT(R)},
        {BIT(A), BIT(B), BIT(START), BIT(Y), BIT(X), BIT(R), BIT(SELECT), BIT(L), BIT(UP),
         BIT(DOWN), BIT(LEFT), BIT(RIGHT)}};
    static const char *const names[2][12] = {
        {"Up", "Down", "Left", "Right", "B", "A", "Y", "X", "L", "R", "Select", "Start"},
        {"Up", "Down", "Left", "Right", "B", "C", "A", "Y", "X", "Z", "Mode", "Start"}};
    static const unsigned desc_ids[12] = {
        RETRO_DEVICE_ID_JOYPAD_UP,    RETRO_DEVICE_ID_JOYPAD_DOWN,   RETRO_DEVICE_ID_JOYPAD_LEFT,
        RETRO_DEVICE_ID_JOYPAD_RIGHT, RETRO_DEVICE_ID_JOYPAD_B,      RETRO_DEVICE_ID_JOYPAD_A,
        RETRO_DEVICE_ID_JOYPAD_Y,     RETRO_DEVICE_ID_JOYPAD_X,      RETRO_DEVICE_ID_JOYPAD_L,
        RETRO_DEVICE_ID_JOYPAD_R,     RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_START};
    for (unsigned family = 0u; family < 2u; family++) {
        for (unsigned port = 0u; port < 2u; port++) {
            for (unsigned storage = 0u; storage < 2u; storage++) {
                uint8_t image[128u + 4096u];
                struct retro_game_info game = {0};
                game.data = image;
                game.size = images_linear(image, 3u, 4096u);
                uint8_t *code = image + 128u;
                size_t n = 0u;
                unsigned shift = port == 0u ? 4u : 0u;
                uint8_t clock = (uint8_t)(1u << shift), latch = (uint8_t)(2u << shift);
                adapter_write(code, &n, 1u, 7u);
                adapter_write(code, &n, 0x0281u, 0u);
                adapter_write(code, &n, 0x0280u, 0u);
                adapter_write(code, &n, 0x0281u, clock | latch);
                if (family == 0u) {
                    adapter_write(code, &n, 0x0280u, clock | latch);
                    adapter_write(code, &n, 0x0280u, 0u);
                }
                for (unsigned bit = 0u; bit < (family == 0u ? 17u : 6u); bit++) {
                    adapter_read(code, &n, family == 0u ? (uint16_t)(12u + port) : 0x0280u,
                                 family == 0u ? 0x80u : (uint8_t)(12u << shift), bit);
                    adapter_write(code, &n, 0x0280u, family == 0u ? clock : latch);
                    adapter_write(code, &n, 0x0280u, 0u);
                }
                adapter_write(code, &n, 0x0281u, 0u);
                adapter_read(code, &n, 0x0280u, 0xFFu, 20u);
                adapter_read(code, &n, 0x0282u, 0xFFu, 21u);
                code[n++] = 0x4Cu;
                code[n++] = 0u;
                code[n++] = 0xF0u;
                CHECK(n < 4090u);
                p_set_environment(env);
                p_init();
                p_set_input_poll(on_poll);
                p_set_input_state(input);
                p_set_controller_port_device(
                    port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, family + 5u));
                p_set_controller_port_device(1u - port,
                                             storage ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2)
                                                     : RETRO_DEVICE_NONE);
                CHECK(p_load_game(&game));
                CHECK_EQ_U64(input_descriptors, 15u);
                for (unsigned i = 0u; i < 12u; i++) {
                    CHECK_EQ_U64(input_list[i].port, port);
                    CHECK_EQ_U64(input_list[i].device, RETRO_DEVICE_JOYPAD);
                    CHECK_EQ_U64(input_list[i].index, 0u);
                    CHECK_EQ_U64(input_list[i].id, desc_ids[i]);
                    check_string("adapter descriptor", input_list[i].description, names[family][i]);
                }
                uint8_t *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
                if (storage && save != NULL)
                    memset(save, 0xA5, 32768u);
                for (unsigned held = 0u; held <= 12u; held++) {
                    pad[port] = held == 12u ? 0u : ids[family][held];
                    run_frames(3u);
                    const uint8_t *ram = p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
                    for (unsigned bit = 0u; bit < (family == 0u ? 17u : 6u); bit++) {
                        uint8_t want = family == 0u
                                           ? (bit == 16u || (held < 12u && held == bit) ? 0u : 128u)
                                           : (uint8_t)(bit < 2u ? 0u : 12u << shift);
                        if (family != 0u && held < 8u && bit == 2u + held / 2u)
                            want &= (uint8_t)~((held % 2u == 0u ? 8u : 4u) << shift);
                        CHECK_EQ_HEX(ram[bit], want);
                    }
                    CHECK_EQ_HEX(ram[21], 0x3Fu);
                    if (family != 0u)
                        CHECK_EQ_HEX(ram[20], held >= 8u && held < 12u
                                                  ? 255u ^ (1u << (shift + held - 8u))
                                                  : 255u);
                }
                pad[port] = BIT(L2) | BIT(R2) | BIT(L3);
                run_frames(3u);
                CHECK_EQ_HEX(((uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM))[21], 0x34u);
                p_set_controller_port_device(1u - port,
                                             RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
                pad[1u - port] = BIT(L) | BIT(R) | BIT(START) | BIT(SELECT) | BIT(X);
                run_frames(3u);
                CHECK_EQ_HEX(((uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM))[21], 0x34u);
                if (storage) {
                    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 32768u);
                    CHECK(strstr(message, "reload") != NULL);
                    for (unsigned i = 0u; save != NULL && i < 32768u; i++)
                        CHECK_EQ_HEX(save[i], 0xA5u);
                }
                pad[0] = pad[1] = 0u;
                stop();
            }
        }
    }
}

/* Fault prevented: a same-call input off-by-one, where a press the frontend
   supplies before retro_run is applied to the previous frame instead of the
   call that polls it. The late-press control applies the same press one call
   later, so the identical journal assertion must fail there, and the next
   call must then show the press. */
static int frame_shows_press(int late, int *late_shows)
{
    int shows;
    if (!late)
        pad[0] = 1u << RETRO_DEVICE_ID_JOYPAD_UP;
    p_run();
    shows = last_entry()[E_SWCHA] == 0xEFu; /* the frame this call returned */
    if (late) {
        pad[0] = 1u << RETRO_DEVICE_ID_JOYPAD_UP;
        p_run();
        *late_shows = last_entry()[E_SWCHA] == 0xEFu;
    }
    pad[0] = 0u;
    if (late)
        p_run(); /* release settles the journal after the control */
    return shows;
}

/* Port 1's and port 2's Up reach SWCHA's bit 4 and bit 0, pulled to 0
   while held (docs/hardware/controllers.md). */
static void case_input(void)
{
    adapter_controls();
    start(0);
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFFu);
    pad[0] = 1u << RETRO_DEVICE_ID_JOYPAD_UP;
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xEFu);
    pad[0] = 0u;
    p_run(); /* a neutral frame leaves the journal current for the one-call check */
    int late_next = 0;
    CHECK_EQ_U64(frame_shows_press(0, NULL), 1u);
    /* The identical assertion fails when the same press arrives one call later. */
    CHECK_EQ_U64(frame_shows_press(1, &late_next), 0u);
    CHECK_EQ_U64(late_next, 1u);
    pad[1] = 1u << RETRO_DEVICE_ID_JOYPAD_UP;
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFEu);
    pad[1] = 0u;
    stop();
    for (unsigned port = 0u; port < 2u; port++) {
        unsigned other = 1u - port;
        p_set_controller_port_device(port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 0));
        p_set_controller_port_device(other, RETRO_DEVICE_NONE);
        start(0);
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFFu);
        memset(mouse_queries, 0, sizeof mouse_queries);
        unsigned polls = poll_calls;
        mouse[port][RETRO_DEVICE_ID_MOUSE_X] = 1;
        mouse[port][RETRO_DEVICE_ID_MOUSE_Y] = 123;
        mouse[port][RETRO_DEVICE_ID_MOUSE_LEFT] = 1;
        p_run();
        CHECK_EQ_U64(poll_calls, polls + 1u);
        CHECK_EQ_U64(mouse_queries[port][RETRO_DEVICE_ID_MOUSE_X], 1u);
        CHECK_EQ_U64(mouse_queries[port][RETRO_DEVICE_ID_MOUSE_LEFT], 1u);
        CHECK_EQ_U64(mouse_queries[port][RETRO_DEVICE_ID_MOUSE_Y], 0u);
        mouse[port][RETRO_DEVICE_ID_MOUSE_X] = 0;
        run_frames(3u);
        CHECK(last_entry()[E_SWCHA] != 0xFFu);
        CHECK_EQ_HEX(last_entry()[port == 0u ? E_INPT4 : E_INPT5] & HI, 0u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
        mouse[port][RETRO_DEVICE_ID_MOUSE_MIDDLE] = 1;
        mouse[port][RETRO_DEVICE_ID_MOUSE_BUTTON_4] = 1;
        mouse[port][RETRO_DEVICE_ID_MOUSE_RIGHT] = 1;
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u);
        unsigned found = 0u;
        for (int i = 0; i < input_descriptors; i++) {
            CHECK(input_list[i].port == port);
            CHECK_EQ_U64(input_list[i].device, RETRO_DEVICE_MOUSE);
            CHECK_EQ_U64(input_list[i].index, 0u);
            found++;
        }
        CHECK_EQ_U64(found, 5u);
        /* Changing provider to a pad with L already held creates no edge. */
        pad[other] = BIT(L);
        p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
        pad[other] = 0u;
        run_frames(3u);
        pad[other] = BIT(L) | BIT(SELECT);
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x7Du);
        stop();
        pad[other] = 0u;
        memset(mouse, 0, sizeof mouse);
        /* Driving remains live beside either installed EEPROM placement;
           later identity changes retain the already published save span. */
        p_set_controller_port_device(port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 0));
        p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2));
        start(0);
        void *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
        CHECK(save != NULL);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 32768u);
        mouse[port][RETRO_DEVICE_ID_MOUSE_LEFT] = 1;
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[port == 0u ? E_INPT4 : E_INPT5] & HI, 0u);
        p_set_controller_port_device(other, UINT32_MAX);
        run_frames(3u);
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 32768u);
        CHECK(strstr(log_text, "unknown controller") != NULL);
        CHECK(strstr(message, "reload") != NULL);
        stop();
        memset(mouse, 0, sizeof mouse);
    }
    for (unsigned family = 1u; family <= 3u; family++) {
        for (unsigned port = 0u; port < 2u; port++) {
            unsigned other = 1u - port;
            for (unsigned storage = 0u; storage < 2u; storage++) {
                p_set_controller_port_device(port,
                                             RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, family));
                p_set_controller_port_device(other,
                                             storage ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2)
                                                     : RETRO_DEVICE_NONE);
                start(0);
                void *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), storage ? 32768u : 0u);
                run_frames(3u);
                memset(mouse_queries, 0, sizeof mouse_queries);
                unsigned before = poll_calls;
                mouse[port][RETRO_DEVICE_ID_MOUSE_X] = 1;
                mouse[port][RETRO_DEVICE_ID_MOUSE_Y] = 1;
                mouse[port][RETRO_DEVICE_ID_MOUSE_RIGHT] = 1;
                mouse[port][RETRO_DEVICE_ID_MOUSE_WHEELUP] = 1;
                p_run();
                CHECK_EQ_U64(poll_calls, before + 1u);
                for (unsigned id = 0u; id < 11u; id++) {
                    bool used = id == RETRO_DEVICE_ID_MOUSE_X || id == RETRO_DEVICE_ID_MOUSE_Y ||
                                id == RETRO_DEVICE_ID_MOUSE_LEFT ||
                                id == RETRO_DEVICE_ID_MOUSE_RIGHT ||
                                id == RETRO_DEVICE_ID_MOUSE_MIDDLE ||
                                id == RETRO_DEVICE_ID_MOUSE_BUTTON_4 ||
                                id == RETRO_DEVICE_ID_MOUSE_BUTTON_5;
                    CHECK_EQ_U64(mouse_queries[port][id], used ? 1u : 0u);
                }
                mouse[port][RETRO_DEVICE_ID_MOUSE_X] = mouse[port][RETRO_DEVICE_ID_MOUSE_Y] = 0;
                run_frames(3u);
                uint8_t nibble = family == 3u ? 12u : 5u;
                CHECK_EQ_HEX(last_entry()[E_SWCHA], port == 0u
                                                        ? (uint8_t)((uint32_t)nibble * 16u + 15u)
                                                        : (uint8_t)(240u + nibble));
                CHECK_EQ_HEX(last_entry()[port == 0u ? E_INPT4 : E_INPT5] & HI,
                             family == 1u ? 0u : HI);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
                mouse[port][RETRO_DEVICE_ID_MOUSE_MIDDLE] = 1;
                mouse[port][RETRO_DEVICE_ID_MOUSE_BUTTON_4] = 1;
                mouse[port][RETRO_DEVICE_ID_MOUSE_BUTTON_5] = 1;
                run_frames(3u);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u);
                CHECK_EQ_U64(input_descriptors, 7u);
                for (int i = 0; i < input_descriptors; i++) {
                    CHECK_EQ_U64(input_list[i].port, port);
                    CHECK_EQ_U64(input_list[i].device, RETRO_DEVICE_MOUSE);
                    CHECK_EQ_U64(input_list[i].index, 0u);
                }
                if (storage) {
                    p_set_controller_port_device(other, RETRO_DEVICE_NONE);
                    run_frames(3u);
                    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 32768u);
                } else {
                    p_set_controller_port_device(other,
                                                 RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
                    pad[other] = BIT(L);
                    run_frames(3u);
                    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
                    pad[other] = 0u;
                }
                stop();
                memset(mouse, 0, sizeof mouse);
            }
        }
    }
    for (unsigned port = 0u; port < 2u; port++) {
        p_set_controller_port_device(port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_LIGHTGUN, 0));
        p_set_controller_port_device(1u - port, RETRO_DEVICE_NONE);
        start(0);
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_TRIGGER] = 1;
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_X] = INT16_MIN;
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_Y] = INT16_MAX;
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFFu);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
        memset(gun_queries, 0, sizeof gun_queries);
        unsigned polls = poll_calls;
        p_run();
        CHECK_EQ_U64(poll_calls, polls + 1u);
        static const unsigned ids[] = {
            RETRO_DEVICE_ID_LIGHTGUN_SCREEN_X, RETRO_DEVICE_ID_LIGHTGUN_SCREEN_Y,
            RETRO_DEVICE_ID_LIGHTGUN_TRIGGER,  RETRO_DEVICE_ID_LIGHTGUN_IS_OFFSCREEN,
            RETRO_DEVICE_ID_LIGHTGUN_RELOAD,   RETRO_DEVICE_ID_LIGHTGUN_START,
            RETRO_DEVICE_ID_LIGHTGUN_SELECT,   RETRO_DEVICE_ID_LIGHTGUN_AUX_A};
        for (unsigned i = 0u; i < sizeof ids / sizeof ids[0]; i++)
            CHECK_EQ_U64(gun_queries[port][ids[i]], 1u);
        CHECK_EQ_U64(gun_queries[port][RETRO_DEVICE_ID_LIGHTGUN_X], 0u);
        CHECK_EQ_U64(gun_queries[port][RETRO_DEVICE_ID_LIGHTGUN_Y], 0u);
        CHECK_EQ_U64(input_descriptors, 8u);
        for (int i = 0; i < input_descriptors; i++) {
            CHECK_EQ_U64(input_list[i].port, port);
            CHECK_EQ_U64(input_list[i].device, RETRO_DEVICE_LIGHTGUN);
            CHECK_EQ_U64(input_list[i].index, 0u);
            CHECK_EQ_U64(input_list[i].id, ids[i]);
        }
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_START] = 1;
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_SELECT] = 1;
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_AUX_A] = 1;
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_TRIGGER] = 0;
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHA], port == 0u ? 0xEFu : 0xFEu);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u);
        set_var("muhtari_left_difficulty", "A");
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x74u);
        gun[port][RETRO_DEVICE_ID_LIGHTGUN_RELOAD] = 1;
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFFu);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x74u);
        /* An ordinary port takes console ownership; gun controls stay
           device-only and descriptors refresh to base IDs. */
        p_set_controller_port_device(1u - port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
        run_frames(3u);
        CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x7Fu);
        CHECK_EQ_U64(input_descriptors, 16u);
        p_set_controller_port_device(port, UINT32_MAX);
        run_frames(3u);
        CHECK_EQ_U64(input_descriptors, 11u);
        stop();
        memset(gun, 0, sizeof gun);
        set_var("muhtari_left_difficulty", "B");
    }
    for (unsigned port = 0u; port < 2u; port++) {
        for (unsigned storage = 0u; storage < 2u; storage++) {
            unsigned other = 1u - port;
            p_set_controller_port_device(port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_ANALOG, 0));
            p_set_controller_port_device(
                other, storage ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2) : RETRO_DEVICE_NONE);
            start(0);
            CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), storage ? 32768u : 0u);
            analog[port][0][0] = INT16_MIN;
            analog[port][1][0] = INT16_MAX;
            analog[port][0][1] = INT16_MAX;
            analog[port][1][1] = INT16_MIN;
            pad[port] = BIT(B) | BIT(START) | BIT(SELECT) | BIT(X) | BIT(L) | BIT(R);
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[E_SWCHA], port == 0u ? 0x7Fu : 0xF7u);
            CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u);
            pad[port] = BIT(A);
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[E_SWCHA], port == 0u ? 0xBFu : 0xFBu);
            CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
            memset(analog_queries, 0, sizeof analog_queries);
            memset(pad_queries, 0, sizeof pad_queries);
            unsigned before_poll = poll_calls;
            p_run();
            CHECK_EQ_U64(poll_calls, before_poll + 1u);
            CHECK_EQ_U64(analog_queries[port][0][0], 1u);
            CHECK_EQ_U64(analog_queries[port][1][0], 1u);
            CHECK_EQ_U64(analog_queries[port][0][1], 0u);
            CHECK_EQ_U64(analog_queries[port][1][1], 0u);
            CHECK_EQ_U64(pad_queries[port][RETRO_DEVICE_ID_JOYPAD_B], 1u);
            CHECK_EQ_U64(pad_queries[port][RETRO_DEVICE_ID_JOYPAD_A], 1u);
            CHECK_EQ_U64(pad_queries[port][RETRO_DEVICE_ID_JOYPAD_START], 1u);
            CHECK_EQ_U64(pad_queries[port][RETRO_DEVICE_ID_JOYPAD_SELECT], 1u);
            CHECK_EQ_U64(pad_queries[port][RETRO_DEVICE_ID_JOYPAD_X], 1u);
            CHECK_EQ_U64(input_descriptors, 7u);
            for (unsigned i = 0u; i < 2u; i++) {
                CHECK_EQ_U64(input_list[i].port, port);
                CHECK_EQ_U64(input_list[i].device, RETRO_DEVICE_ANALOG);
                CHECK_EQ_U64(input_list[i].index, i);
                CHECK_EQ_U64(input_list[i].id, RETRO_DEVICE_ID_ANALOG_X);
            }
            /* An ordinary pad takes console ownership; paddle buttons
               remain reachable and L/R do not become difficulty edges. */
            if (!storage) {
                p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
                pad[port] = BIT(START) | BIT(SELECT) | BIT(X);
                pad[other] = 0u;
                run_frames(3u);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
            }
            pad[port] = 0u;
            memset(analog, 0, sizeof analog);
            stop();
        }
    }
    /* The twelve keys use base RetroPad queries exactly once each; none
       of their old console shortcut identities changes a switch. */
    static const unsigned key_ids[12] = {
        RETRO_DEVICE_ID_JOYPAD_Y,      RETRO_DEVICE_ID_JOYPAD_UP,   RETRO_DEVICE_ID_JOYPAD_X,
        RETRO_DEVICE_ID_JOYPAD_LEFT,   RETRO_DEVICE_ID_JOYPAD_B,    RETRO_DEVICE_ID_JOYPAD_RIGHT,
        RETRO_DEVICE_ID_JOYPAD_L,      RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_R,
        RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_A,    RETRO_DEVICE_ID_JOYPAD_START};
    static const char *const key_names[12] = {"Key 1", "Key 2", "Key 3", "Key 4", "Key 5", "Key 6",
                                              "Key 7", "Key 8", "Key 9", "Key *", "Key 0", "Key #"};
    for (unsigned port = 0u; port < 2u; port++) {
        for (unsigned storage = 0u; storage < 2u; storage++) {
            unsigned other = 1u - port;
            p_set_controller_port_device(port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 4));
            p_set_controller_port_device(
                other, storage ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2) : RETRO_DEVICE_NONE);
            start(0);
            void *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
            CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), storage ? 32768u : 0u);
            CHECK_EQ_U64(input_descriptors, 15u);
            for (unsigned k = 0u; k < 12u; k++) {
                CHECK_EQ_U64(input_list[k].port, port);
                CHECK_EQ_U64(input_list[k].device, RETRO_DEVICE_JOYPAD);
                CHECK_EQ_U64(input_list[k].index, 0u);
                CHECK_EQ_U64(input_list[k].id, key_ids[k]);
                check_string("key descriptor", input_list[k].description, key_names[k]);
                pad[port] = 1u << key_ids[k];
                run_frames(3u);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
                CHECK_EQ_HEX(last_entry()[E_SWCHA], 0xFFu);
            }
            pad[port] = 0u;
            for (unsigned k = 0u; k < 12u; k++)
                pad[port] |= 1u << key_ids[k];
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
            memset(pad_queries, 0, sizeof pad_queries);
            unsigned before = poll_calls;
            p_run();
            CHECK_EQ_U64(poll_calls, before + 1u);
            for (unsigned k = 0u; k < 12u; k++)
                CHECK_EQ_U64(pad_queries[port][key_ids[k]], 1u);
            pad[port] |= BIT(L2) | BIT(R2) | BIT(L3);
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u);
            set_var("muhtari_left_difficulty", "A");
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x74u);
            set_var("muhtari_left_difficulty", "B");
            if (storage) {
                p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 4));
                run_frames(3u);
                CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 32768u);
                CHECK(strstr(message, "reload") != NULL);
            } else {
                p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 4));
                CHECK_EQ_U64(input_descriptors, 27u);
                p_set_controller_port_device(other, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
                pad[other] = BIT(L) | BIT(R) | BIT(START) | BIT(SELECT) | BIT(X);
                run_frames(3u);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x34u); /* new provider creates no L/R edge */
                p_set_controller_port_device(other, RETRO_DEVICE_NONE);
                pad[port] = BIT(L) | BIT(R) | BIT(SELECT) | BIT(START) | BIT(X);
                run_frames(3u);
                CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
            }
            pad[0] = pad[1] = 0u;
            stop();
        }
    }
}

/* ProSystem's RetroPad layout (HOSTS-AND-INTEGRATION section 1, Input) on
   the input cartridge, which leaves both ports in one-button mode: button 1
   reads 1 on INPT0 [INPT2] and button 2 on INPT1 [INPT3], and either pulls
   INPT4 [INPT5] to 0 (docs/hardware/controllers.md). Select, Start and X
   on port 1 are Select, Pause and Reset, read 0 on SWCHB D1, D3 and D0;
   port 2's do nothing. L and R flip the left and right difficulty on each
   press, read 1 on SWCHB D6 and D7 at A. A Joystick's B and A both fire. */
static void case_layout(void)
{
    uint8_t e[8];
    start(0);
    run_frames(3u);
    press(0u, BIT(B), e);
    CHECK_EQ_HEX(e[E_INPT0] & HI, HI);
    CHECK_EQ_HEX(e[E_INPT1] & HI, 0u);
    CHECK_EQ_HEX(e[E_INPT4] & HI, 0u);
    press(0u, BIT(A), e);
    CHECK_EQ_HEX(e[E_INPT0] & HI, 0u);
    CHECK_EQ_HEX(e[E_INPT1] & HI, HI);
    CHECK_EQ_HEX(e[E_INPT4] & HI, 0u);
    press(1u, BIT(B), e);
    CHECK_EQ_HEX(e[E_INPT2] & HI, HI);
    CHECK_EQ_HEX(e[E_INPT5] & HI, 0u);
    press(1u, BIT(A), e);
    CHECK_EQ_HEX(e[E_INPT3] & HI, HI);
    CHECK_EQ_HEX(e[E_INPT5] & HI, 0u);
    press(0u, BIT(SELECT), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x3Du);
    press(0u, BIT(START), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x37u);
    press(0u, BIT(X), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x3Eu);
    press(1u, BIT(SELECT) | BIT(START) | BIT(X) | BIT(L) | BIT(R), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x3Fu);
    /* A press edge flips the switch, and it stays there once released. */
    message[0] = '\0';
    press(0u, BIT(L), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x7Fu);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x7Fu);
    CHECK(strstr(message, "Left difficulty: A") != NULL);
    press(0u, BIT(R), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0xFFu);
    CHECK(strstr(message, "Right difficulty: A") != NULL);
    press(0u, BIT(L), e);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0xBFu);
    CHECK(strstr(message, "Left difficulty: B") != NULL);
    press(0u, BIT(R), e);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
    /* Joystick: no INPT0-INPT3, and A fires like B. */
    p_set_controller_port_device(0u, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1));
    press(0u, BIT(A), e);
    CHECK_EQ_HEX(e[E_INPT1] & HI, 0u);
    CHECK_EQ_HEX(e[E_INPT4] & HI, 0u);
    press(0u, BIT(B), e);
    CHECK_EQ_HEX(e[E_INPT0] & HI, 0u);
    CHECK_EQ_HEX(e[E_INPT4] & HI, 0u);
    stop();

    /* Refused storage requests must retain the loaded joystick's A mapping,
       including options combined with an Auto callback on ProLine metadata. */
    for (unsigned hsc = 0u; hsc < 2u; hsc++) {
        for (unsigned port = 0u; port < 2u; port++) {
            const char *key = port == 0u ? "muhtari_battery_port1" : "muhtari_battery_port2";
            unsigned fire = port == 0u ? E_INPT4 : E_INPT5;
            unsigned joystick = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1);
            set_var("muhtari_hsc", hsc ? "on" : "off");
            p_set_controller_port_device(port, joystick);
            start(0);
            void *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
            size_t bytes = hsc ? 2048u : 0u;
            CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), bytes);
            CHECK((save == NULL) == (bytes == 0u));
            pad[port] = BIT(A);
            run_frames(3u);
            CHECK_EQ_HEX(last_entry()[fire] & HI, 0u);
            for (unsigned option = 0u; option < 2u; option++) {
                for (unsigned serial = 0u; serial < 2u; serial++) {
                    p_set_controller_port_device(port, joystick);
                    set_var(key, "auto");
                    run_frames(3u);
                    CHECK_EQ_HEX(last_entry()[fire] & HI, 0u);
                    unsigned before = message_calls;
                    p_set_controller_port_device(
                        port, option ? RETRO_DEVICE_JOYPAD
                                     : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, serial + 2u));
                    if (option)
                        set_var(key, serial ? "atarivox" : "savekey");
                    run_frames(3u);
                    CHECK_EQ_HEX(last_entry()[fire] & HI, 0u);
                    CHECK_EQ_U64(message_calls, before + 1u);
                    CHECK(strstr(message, "reload") != NULL);
                    run_frames(3u);
                    CHECK_EQ_HEX(last_entry()[fire] & HI, 0u);
                    CHECK_EQ_U64(message_calls, before + 1u);
                    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), bytes);
                    for (size_t i = 0u; i < bytes; i++)
                        CHECK_EQ_U64(((uint8_t *)save)[i], 0xFFu);
                }
            }
            pad[port] = 0u;
            stop();
            set_var(key, "auto");
        }
    }
    set_var("muhtari_hsc", "auto");
}

/* The controller list on both ports is Auto, ProLine, Joystick and None;
   None unplugs the port, whose pins then read released. The input
   descriptors name the 11 inputs of port 1 and the 6 of port 2. */
static void case_devices(void)
{
    gun[0][RETRO_DEVICE_ID_LIGHTGUN_IS_OFFSCREEN] = 1;
    gun[1][RETRO_DEVICE_ID_LIGHTGUN_IS_OFFSCREEN] = 1;
    static const char *const names[15] = {"Auto (cartridge header)",
                                          "ProLine",
                                          "Joystick",
                                          "None",
                                          "SaveKey",
                                          "AtariVox EEPROM",
                                          "Driving",
                                          "XG-1",
                                          "Paddle pair",
                                          "Keypad",
                                          "CX22",
                                          "ST mouse",
                                          "Amiga mouse",
                                          "SNES2Atari",
                                          "Mega7800"};
    static const unsigned ids[15] = {RETRO_DEVICE_JOYPAD,
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1),
                                     RETRO_DEVICE_NONE,
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 3),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 0),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_LIGHTGUN, 0),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_ANALOG, 0),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 4),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 1),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 2),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_MOUSE, 3),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 5),
                                     RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 6)};
    uint8_t e[8];
    unsigned port, t;
    start(0);
    CHECK(controller_info != NULL);
    for (port = 0; controller_info != NULL && port < 2u; port++) {
        CHECK_EQ_U64(controller_info[port].num_types, 15u);
        for (t = 0; t < 15u && t < controller_info[port].num_types; t++) {
            check_string("controller", controller_info[port].types[t].desc, names[t]);
            CHECK_EQ_U64(controller_info[port].types[t].id, ids[t]);
        }
    }
    if (controller_info != NULL) {
        CHECK(controller_info[2].types == NULL && controller_info[2].num_types == 0u);
    }
    CHECK_EQ_U64(input_descriptors, 17);
    for (t = 0; input_list != NULL && (int)t < input_descriptors; t++) {
        CHECK(input_list[t].port < 2u && input_list[t].device == RETRO_DEVICE_JOYPAD);
        CHECK(input_list[t].id <= RETRO_DEVICE_ID_JOYPAD_R);
    }
    run_frames(3u);
    press(0u, BIT(UP), e);
    CHECK_EQ_HEX(e[E_SWCHA], 0xEFu);
    p_set_controller_port_device(0u, RETRO_DEVICE_NONE);
    press(0u, BIT(UP) | BIT(B) | BIT(A), e);
    CHECK_EQ_HEX(e[E_SWCHA], 0xFFu);
    CHECK_EQ_HEX(e[E_INPT0] & HI, 0u);
    CHECK_EQ_HEX(e[E_INPT4] & HI, HI);
    p_set_controller_port_device(0u, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
    press(0u, BIT(UP), e);
    CHECK_EQ_HEX(e[E_SWCHA], 0xEFu);
    stop();

    /* Auto keeps the core's ordinary-device fallback on either header port.
       Unknown header bytes resolve to None; explicit None always unplugs. */
    static const uint8_t headers[] = {MUHTARI_PORT_NONE,
                                      MUHTARI_PORT_PROLINE,
                                      MUHTARI_PORT_LIGHTGUN,
                                      MUHTARI_PORT_PADDLE,
                                      MUHTARI_PORT_TRAKBALL,
                                      MUHTARI_PORT_JOYSTICK,
                                      MUHTARI_PORT_DRIVING,
                                      MUHTARI_PORT_KEYPAD,
                                      MUHTARI_PORT_ST_MOUSE,
                                      MUHTARI_PORT_AMIGA_MOUSE,
                                      MUHTARI_PORT_SNES2ATARI,
                                      MUHTARI_PORT_MEGA7800,
                                      13u,
                                      255u};
    static const unsigned selections[] = {RETRO_DEVICE_JOYPAD, RETRO_DEVICE_NONE,
                                          RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0),
                                          UINT32_MAX};
    for (port = 0u; port < 2u; port++) {
        uint8_t original = files[0][55u + port];
        for (size_t h = 0u; h < sizeof headers / sizeof headers[0]; h++) {
            files[0][55u + port] = headers[h];
            log_used = 0u;
            log_text[0] = '\0';
            start(0);
            pad[0] = BIT(UP) | BIT(SELECT) | BIT(A);
            pad[1] = BIT(UP) | BIT(A);
            for (unsigned s = 0u; s < sizeof selections / sizeof selections[0]; s++) {
                p_set_controller_port_device(port, selections[s]);
                run_frames(3u);
                bool unplugged = s == 1u || s == 3u ||
                                 (s != 2u && (headers[h] == MUHTARI_PORT_NONE ||
                                              headers[h] > MUHTARI_PORT_MEGA7800));
                bool joystick = s != 1u && s != 2u && headers[h] == MUHTARI_PORT_JOYSTICK;
                const uint8_t *entry = last_entry();
                bool driving = s == 0u && headers[h] == MUHTARI_PORT_DRIVING;
                bool light = s == 0u && headers[h] == MUHTARI_PORT_LIGHTGUN;
                bool paddle = s == 0u && headers[h] == MUHTARI_PORT_PADDLE;
                bool keypad = s == 0u && headers[h] == MUHTARI_PORT_KEYPAD;
                bool snes = s == 0u && headers[h] == MUHTARI_PORT_SNES2ATARI;
                bool mega = s == 0u && headers[h] == MUHTARI_PORT_MEGA7800;
                bool mouse_device = s == 0u && (headers[h] == MUHTARI_PORT_TRAKBALL ||
                                                headers[h] == MUHTARI_PORT_ST_MOUSE ||
                                                headers[h] == MUHTARI_PORT_AMIGA_MOUSE);
                bool mouse_pot = mouse_device && headers[h] != MUHTARI_PORT_TRAKBALL;
                CHECK_EQ_HEX(entry[E_SWCHA],
                             paddle ? (port == 0u ? 0xBEu : 0xEBu)
                             : unplugged || driving || keypad || snes || mouse_device
                                 ? (port == 0u ? 0xFEu : 0xEFu)
                                 : 0xEEu);
                CHECK_EQ_HEX(entry[E_SWCHB],
                             port == 0u && (unplugged || driving || light || paddle || keypad ||
                                            snes || mega || mouse_device)
                                 ? 0x3Fu
                                 : 0x3Du);
                for (unsigned p = 0u; p < 2u; p++) {
                    bool empty =
                        p == port && (unplugged || driving || light || snes || mouse_device);
                    bool stick = p == port && joystick;
                    CHECK_EQ_HEX(entry[p == 0u ? E_INPT4 : E_INPT5] & HI,
                                 empty || (p == port && (paddle || keypad)) ? HI : 0u);
                    CHECK_EQ_HEX(entry[p == 0u ? E_INPT1 : E_INPT3] & HI,
                                 (empty && !mouse_pot) || stick ? 0u : HI);
                }
                CHECK(strstr(log_text, "input request refused") == NULL);
            }
            pad[0] = pad[1] = 0u;
            stop();
        }
        files[0][55u + port] = original;
    }
}

/* FNV-1a over the last frame received. */
static uint64_t frame_hash(void)
{
    return fnv1a(FNV_BASIS, frame, sizeof frame);
}

/* Runs n frames and keeps each frame's hash. */
static void hash_frames(uint64_t *out, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; i++) {
        p_run();
        out[i] = frame_hash();
    }
}

/* Restart is a power cycle: after some play, a flipped difficulty and a
   held button, retro_reset gives the frames of a fresh load. */
static void case_reset(void)
{
    uint64_t fresh[8], again[8];
    uint8_t e[8];
    unsigned i;
    start(0);
    hash_frames(fresh, 8u);
    press(0u, BIT(L), e);
    CHECK_EQ_HEX(e[E_SWCHB], 0x7Fu);
    run_frames(20u);
    p_reset();
    hash_frames(again, 8u);
    for (i = 0; i < 8u; i++) {
        if (fresh[i] != again[i]) {
            fprintf(stderr, "frame %u after reset differs from a fresh load\n", i + 1u);
            check_failures++;
        }
    }
    stop();
}

/* Writes bytes from files[1] to dir/name. */
static void put_bios(const char *dir, const char *name, size_t bytes)
{
    char path[1024];
    FILE *f;
    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        CHECK_EQ_U64(fwrite(files[1], 1u, bytes, f), bytes);
        CHECK_EQ_U64(fclose(f), 0);
    }
}

static void drop_bios(const char *dir, const char *name)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    (void)remove(path);
}

/* A BIOS-rejected cart still delivers one video callback per run, and
   reports the failure once, including again after Restart. */
static void frame_failure(void)
{
    uint8_t footer = files[0][file_sizes[0] - 8u];
    files[0][file_sizes[0] - 8u] &= 0xFEu;
    start(0);
    for (unsigned restart = 0; restart < 2u; restart++) {
        unsigned messages = message_calls;
        unsigned run;
        for (run = 0; run < 30u && message_calls == messages; run++) {
            int videos = video_calls;
            int batches = batch_calls;
            int nulls = video_null;
            uint64_t previous = frame_hash();
            p_run();
            CHECK_EQ_U64(video_calls, videos + 1);
            if (message_calls != messages) {
                CHECK_EQ_U64(video_null, nulls);
                CHECK_EQ_U64(frame_hash(), previous);
                CHECK_EQ_U64(batch_calls, batches);
            }
        }
        CHECK(run < 30u);
        CHECK_EQ_U64(message_calls, messages + 1u);
        CHECK(strstr(message, "BIOS rejected") != NULL);
        CHECK(strstr(log_text, "frame failed:") != NULL);
        size_t logged = log_used;
        uint64_t previous = frame_hash();
        int videos = video_calls, nulls = video_null, batches = batch_calls;
        size_t samples = sample_frames;
        run_frames(3u);
        CHECK_EQ_U64(video_calls, videos + 3);
        CHECK_EQ_U64(video_null, nulls);
        CHECK_EQ_U64(frame_hash(), previous);
        CHECK_EQ_U64(video_width, W);
        CHECK_EQ_U64(video_height, H);
        CHECK_EQ_U64(video_pitch, W * 4u);
        CHECK_EQ_U64(batch_calls, batches);
        CHECK_EQ_U64(sample_frames, samples);
        CHECK_EQ_U64(message_calls, messages + 1u);
        CHECK_EQ_U64(log_used, logged);
        p_reset();
    }
    p_set_video_refresh(NULL);
    run_frames(30u);
    stop();
    files[0][file_sizes[0] - 8u] = footer;
}

/* muhtari_boot = bios boots through a BIOS file in the system directory,
   under either name, and logs its SHA-256: frame 120 shows the BIOS, not
   the title the fast boot shows there. With no file the core says so and
   gives the fast boot's frames. */
#define BIOS_FRAMES 120u
static void case_bios(const char *dir)
{
    static const char *const names[2] = {"7800 BIOS (U).rom", "7800 BIOS (E).rom"};
    static uint64_t fast[BIOS_FRAMES], bios[BIOS_FRAMES], fallback[BIOS_FRAMES];
    uint8_t digest[32];
    char hex[65];
    muhtari__sha256 sha;
    unsigned n, i;

    muhtari__sha256_init(&sha);
    muhtari__sha256_update(&sha, files[1], file_sizes[1]);
    muhtari__sha256_final(&sha, digest);
    muhtari__sha256_hex(digest, hex);
    system_dir = dir;
    drop_bios(dir, names[0]);
    drop_bios(dir, names[1]);

    start(0);
    hash_frames(fast, BIOS_FRAMES);
    stop();
    for (n = 0; n < 2u; n++) {
        put_bios(dir, names[n], file_sizes[1]);
        set_var("muhtari_boot", "bios");
        log_used = 0u;
        log_text[0] = '\0';
        start(0);
        hash_frames(bios, BIOS_FRAMES);
        stop();
        drop_bios(dir, names[n]);
        CHECK(strstr(log_text, names[n]) != NULL);
        CHECK(strstr(log_text, hex) != NULL);
        CHECK(bios[BIOS_FRAMES - 1u] != fast[BIOS_FRAMES - 1u]);
    }
    /* A damaged first file must not hide the usable second file. */
    put_bios(dir, names[0], 17u);
    put_bios(dir, names[1], file_sizes[1]);
    log_used = 0u;
    log_text[0] = message[0] = '\0';
    start(0);
    hash_frames(fallback, BIOS_FRAMES);
    stop();
    CHECK(strstr(log_text, "BIOS (U).rom: not a 4 KiB or 16 KiB BIOS image") != NULL);
    CHECK(strstr(log_text, "BIOS (E).rom, SHA-256") != NULL);
    CHECK(strstr(log_text, "fast boot") == NULL);
    CHECK_EQ_U64(message[0], 0u);
    for (i = 0; i < BIOS_FRAMES; i++) {
        CHECK_EQ_U64(fallback[i], bios[i]);
    }
    drop_bios(dir, names[1]);
    put_bios(dir, names[0], file_sizes[1]);
    frame_failure();
    drop_bios(dir, names[0]);
    log_used = 0u;
    log_text[0] = '\0';
    start(0);
    hash_frames(fallback, BIOS_FRAMES);
    stop();
    CHECK(strstr(log_text, "fast boot") != NULL);
    for (i = 0; i < BIOS_FRAMES; i++) {
        CHECK_EQ_U64(fallback[i], fast[i]);
    }
    set_var("muhtari_boot", "fast");
    system_dir = NULL;
}

/* The core declares its options through SET_CORE_OPTIONS_V2, or the
   v1 call when the frontend has only that. The difficulty options set the
   switches at load and at Restart; a change mid-game sets them at once. */
static void check_keys(void)
{
    static const char *const keys[9] = {"muhtari_boot",
                                        "muhtari_region",
                                        "muhtari_palette",
                                        "muhtari_left_difficulty",
                                        "muhtari_right_difficulty",
                                        "muhtari_hsc",
                                        "muhtari_expansion",
                                        "muhtari_battery_port1",
                                        "muhtari_battery_port2"};
    unsigned k;
    for (k = 0; k < 9u; k++) {
        check_string("option key", option_keys[k], keys[k]);
    }
    CHECK(option_keys[9] == NULL);
}

static void case_options(void)
{
    uint8_t e[8];
    size_t k;
    options_version = 1u;
    p_set_environment(env);
    CHECK_EQ_U64(option_set_with, 1);
    check_keys();
    p_deinit();
    for (k = 0; k < sizeof option_keys / sizeof option_keys[0]; k++) {
        option_keys[k] = NULL;
    }
    options_version = 2u;

    set_var("muhtari_left_difficulty", "A");
    set_var("muhtari_right_difficulty", "A");
    start(0);
    CHECK_EQ_U64(option_set_with, 2);
    check_keys();
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0xFFu);
    set_var("muhtari_right_difficulty", "B");
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x7Fu);
    press(0u, BIT(L), e);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x3Fu);
    p_reset();
    run_frames(3u);
    CHECK_EQ_HEX(last_entry()[E_SWCHB], 0x7Fu);
    stop();
    set_var("muhtari_left_difficulty", "B");
}

/* Where the map must put a span of CPU addresses: no memory, system RAM
   from byte at, the RIOT's RAM, cartridge RAM, or the content file from
   byte at. */
enum { NOTHING, RAM, RIOT, CART_RAM, ROM };
typedef struct want_span {
    uint32_t start, end;
    int kind;
    size_t at;
    uint64_t flags;
} want_span;

/* The spans every cartridge shares (HOSTS-AND-INTEGRATION section 2): page
   0's and page 1's RAM shadows at $2040 and $2140, the RIOT's RAM, system
   RAM, and its second half again at $2800. */
#define SHARED_SPANS                                                                               \
    {0x0040u, 0x0100u, RAM, 0x0840u, 0u}, {0x0140u, 0x0200u, RAM, 0x0940u, 0u},                    \
        {0x0480u, 0x0500u, RIOT, 0u, 0u}, {0x1800u, 0x2800u, RAM, 0u, RETRO_MEMDESC_SYSTEM_RAM},   \
        {0x2800u, 0x3000u, RAM, 0x0800u, 0u}

/* Find the unique descriptor covering a byte in this contiguous map. */
static const struct retro_memory_descriptor *descriptor_at(uint32_t addr)
{
    const struct retro_memory_descriptor *hit = NULL;
    unsigned i, n = 0;
    for (i = 0; i < memory_map->num_descriptors; i++) {
        const struct retro_memory_descriptor *d = &memory_map->descriptors[i];
        if (addr >= d->start && addr - d->start < d->len) {
            hit = d;
            n++;
        }
    }
    if (n != 1u) {
        fprintf(stderr, "address $%04x is in %u descriptors\n", (unsigned)addr, n);
        check_failures++;
        return NULL;
    }
    return hit;
}

static const uint8_t *resolve(uint32_t addr, uint64_t *flags)
{
    const struct retro_memory_descriptor *hit = descriptor_at(addr);
    *flags = hit != NULL ? hit->flags : 0u;
    if (hit == NULL || hit->ptr == NULL)
        return NULL;
    return (const uint8_t *)hit->ptr + hit->offset + (addr - hit->start);
}

static uint8_t *practice_position(void)
{
    CHECK(memory_map != NULL && memory_map->descriptors != NULL);
    if (memory_map == NULL || memory_map->descriptors == NULL)
        return NULL;
    const struct retro_memory_descriptor *d = descriptor_at(0x4000u);
    if (d == NULL || d->ptr == NULL || d->start != 0x4000u || d->len != 0x4000u ||
        d->offset != 0u || d->select != 0u || d->disconnect != 0u || d->flags != 0u) {
        fprintf(stderr, "SuperGame Motion needs writable cartridge RAM at CPU $4000\n");
        check_failures++;
        return NULL;
    }
    return d->ptr;
}

static bool practice_pixels(unsigned left)
{
    /* The scene draws one 8x8 square and a black background. */
    for (unsigned y = 0u; y < 242u; y++) {
        for (unsigned x = 0u; x < W; x++) {
            uint32_t pixel;
            memcpy(&pixel, frame + (y * W + x) * sizeof pixel, sizeof pixel);
            bool foreground = x >= left && x < left + 8u && y >= 82u && y < 90u;
            if (((pixel & 0xFFFFFFu) != 0u) != foreground)
                return false;
        }
    }
    return true;
}

static void check_practice_position(unsigned position, unsigned left)
{
    video_calls = video_null = 0;
    p_run();
    CHECK_EQ_U64(video_calls, 1u);
    CHECK_EQ_U64(video_null, 0u);
    CHECK_EQ_U64(pixel_format, RETRO_PIXEL_FORMAT_XRGB8888);
    CHECK_EQ_U64(video_width, W);
    CHECK_EQ_U64(video_height, 242u);
    CHECK(video_pitch >= (size_t)W * 4u);
    CHECK(practice_pixels(left));
    const uint8_t *byte = practice_position();
    if (byte != NULL)
        CHECK_EQ_U64(*byte, position);
}

static void practice_edit_and_restore(void)
{
    uint8_t *position = practice_position();
    size_t bytes = p_serialize_size();
    CHECK(bytes > 0u && bytes <= TEST_STATE_MAX_BYTES);
    if (position == NULL || bytes == 0u || bytes > TEST_STATE_MAX_BYTES)
        return;
    uint8_t *right_state = malloc(bytes * 2u);
    CHECK(right_state != NULL);
    if (right_state == NULL)
        return;
    uint8_t *left_state = right_state + bytes;
    uint8_t previous = *position;
    bool saved_right = p_serialize(right_state, bytes);
    CHECK(saved_right);

    *position = 32u;
    check_practice_position(32u, 64u);
    check_practice_position(32u, 64u);
    bool saved_left = p_serialize(left_state, bytes);
    CHECK(saved_left);

    position = practice_position();
    if (position != NULL) {
        *position = previous;
        check_practice_position(96u, 192u);
    }
    if (saved_left && saved_right) {
        CHECK(p_unserialize(left_state, bytes));
        check_practice_position(32u, 64u);
        CHECK(p_unserialize(right_state, bytes));
        check_practice_position(96u, 192u);
    }
    free(right_state);
}

static bool run_practice_reset(int slot)
{
    static const char expected[] =
        "3ca708bbb9768e67ec8d00007845e16070fecfe16eaccae64f544f5f4301e773";
    muhtari__sha256 sha;
    uint8_t digest[32];
    char hex[65];
    muhtari__sha256_init(&sha);
    muhtari__sha256_update(&sha, files[slot], file_sizes[slot]);
    muhtari__sha256_final(&sha, digest);
    muhtari__sha256_hex(digest, hex);
    if (strcmp(hex, expected) != 0)
        return false;

    memory_map = NULL;
    start(slot);
    run_frames(18u);
    check_practice_position(32u, 64u);
    unsigned right_queries = pad_queries[0][RETRO_DEVICE_ID_JOYPAD_RIGHT];
    pad[0] = (uint16_t)(1u << RETRO_DEVICE_ID_JOYPAD_RIGHT);
    check_practice_position(96u, 192u);
    CHECK(pad_queries[0][RETRO_DEVICE_ID_JOYPAD_RIGHT] > right_queries);
    pad[0] = 0u;
    check_practice_position(96u, 192u);
    check_practice_position(96u, 192u);
    practice_edit_and_restore();
    stop();
    return true;
}

static void case_practice_reset(void)
{
    CHECK(!run_practice_reset(1));
    CHECK(memory_map == NULL && video_calls == 0);
    CHECK(run_practice_reset(0));
    CHECK(run_practice_reset(0));
}

/* Checks every descriptor's shape and every address of the CPU bus against
   want: the right byte, no memory outside the spans, the right flags. A
   descriptor with select 0 has a power-of-two length (libretro.h L3634),
   here aligned to its start, and one with no memory has no flags (L3582). */
static void check_map(const want_span *want, unsigned n, const unsigned char *file)
{
    const uint8_t *ram = (const uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    const uint8_t *first[8] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    unsigned i, bad = 0;
    uint32_t addr;
    CHECK(memory_map != NULL && ram != NULL);
    if (memory_map == NULL || ram == NULL) {
        return;
    }
    for (i = 0; i < memory_map->num_descriptors; i++) {
        const struct retro_memory_descriptor *d = &memory_map->descriptors[i];
        CHECK(d->select == 0u && d->disconnect == 0u && d->len != 0u);
        CHECK((d->len & (d->len - 1u)) == 0u && d->start % (d->len != 0u ? d->len : 1u) == 0u);
        CHECK(d->ptr != NULL || d->flags == 0u);
    }
    for (addr = 0; addr < 0x10000u; addr++) {
        const want_span *w = NULL;
        const uint8_t *expect = NULL;
        unsigned at = 0u;
        uint64_t flags;
        const uint8_t *got = resolve(addr, &flags);
        int ok;
        for (i = 0; i < n; i++) {
            if (addr >= want[i].start && addr < want[i].end) {
                w = &want[i];
                at = i;
            }
        }
        if (w != NULL && w->kind != RAM && first[at] == NULL && got != NULL) {
            first[at] = got - (addr - w->start); /* the span's own base */
        }
        if (w == NULL) {
            ok = got == NULL && flags == 0u;
        } else if (w->kind == RAM) {
            expect = ram + w->at + (addr - w->start);
            ok = got == expect && flags == w->flags;
        } else {
            expect = first[at] + (addr - w->start);
            ok = got != NULL && got == expect && flags == w->flags &&
                 (w->kind != ROM || *got == file[w->at + (addr - w->start)]) &&
                 (w->kind == ROM || got < ram || got >= ram + 4096);
        }
        if (!ok && bad++ == 0u) {
            fprintf(stderr, "address $%04x: flags %llx, %s\n", (unsigned)addr,
                    (unsigned long long)flags, got == NULL ? "no memory" : "wrong byte");
        }
    }
    CHECK_EQ_U64(bad, 0u);
}

/* The achievement map (HOSTS-AND-INTEGRATION section 2): the shared spans,
   unbanked cartridge RAM at $4000 and the fixed ROM as CONST. Registers,
   $3000-$3FFF and banked windows have no memory. Linear: the input
   cartridge's 48 KiB from $4000. SuperGame with RAM: doublebuffer's RAM at
   $4000 and its last bank at $C000. SuperGame 2^n + 1: sg144's bank 0 at
   $4000 and its last bank at $C000. */
static void case_memory_map(void)
{
    static const want_span linear[] = {SHARED_SPANS,
                                       {0x4000u, 0x10000u, ROM, 128u, RETRO_MEMDESC_CONST}};
    want_span ram_cart[] = {SHARED_SPANS,
                            {0x4000u, 0x8000u, CART_RAM, 0u, 0u},
                            {0xC000u, 0x10000u, ROM, 0u, RETRO_MEMDESC_CONST}};
    want_span bank0[] = {SHARED_SPANS,
                         {0x4000u, 0x8000u, ROM, 128u, RETRO_MEMDESC_CONST},
                         {0xC000u, 0x10000u, ROM, 0u, RETRO_MEMDESC_CONST}};
    int slot;
    ram_cart[6].at = file_sizes[1] - 0x4000u;
    bank0[6].at = file_sizes[2] - 0x4000u;
    for (slot = 0; slot < 3; slot++) {
        memory_map = NULL;
        achievements = -1;
        start(slot);
        CHECK_EQ_U64(achievements, 1);
        if (slot == 0) {
            check_map(linear, 6u, files[0]);
        } else {
            check_map(slot == 1 ? ram_cart : bank0, 7u, files[slot]);
        }
        stop();
    }
    /* Real loaded-module replacement: restore the physical XM save before
       its CPU program enables HSC, then unload/fail/reload another profile. */
    static uint8_t image[128u + 262144u];
    static const uint8_t program[] = {0xA9u, 0x68u, 0x8Du, 0x70u, 0x04u,
                                      0xEEu, 0x00u, 0x10u, 0x02u};
    static const char *const profiles[] = {"xm", "off", "xboard"};
    want_span stable[] = {SHARED_SPANS,
                          {0xC000u, 0x10000u, ROM, 128u + 114688u, RETRO_MEMDESC_CONST}};
    for (unsigned profile = 0u; profile < 3u; profile++) {
        struct retro_game_info game = {0};
        game.data = image;
        game.size = images_bankset(image, 128u, 3u);
        memcpy(image + 128u + 114688u + 0x100u, program, sizeof program);
        image[128u + 131072u - 4u] = 0u;
        image[128u + 131072u - 3u] = 0xC1u;
        set_var("muhtari_expansion", profiles[profile]);
        set_var("muhtari_hsc", profile == 0u ? "auto" : "off");
        p_set_environment(env);
        CHECK(p_load_game(&game));
        check_map(stable, 6u, image);
        struct retro_memory_descriptor original[64];
        CHECK(memory_map->num_descriptors <= 64u);
        unsigned count = memory_map->num_descriptors;
        if (count <= 64u)
            memcpy(original, memory_map->descriptors, count * sizeof original[0]);
        uint8_t *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), profile == 0u ? 2048u : 0u);
        CHECK((save != NULL) == (profile == 0u));
        if (save != NULL)
            save[0] = 0x43u;
        p_run();
        if (save != NULL) {
            CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
            CHECK_EQ_U64(save[0], 0x44u);
        }
        check_map(stable, 6u, image);
        p_reset();
        if (save != NULL)
            CHECK_EQ_U64(save[0], 0x44u);
        check_map(stable, 6u, image);
        CHECK_EQ_U64(memory_map->num_descriptors, count);
        if (count <= 64u)
            CHECK(memcmp(original, memory_map->descriptors, count * sizeof original[0]) == 0);
        p_unload_game();
        CHECK_EQ_U64(memory_map->num_descriptors, 0u);
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
        CHECK(p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) == NULL);
        game.size = 3u;
        CHECK(!p_load_game(&game));
        CHECK_EQ_U64(memory_map->num_descriptors, 0u);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    }

    /* The real loaded module must keep only Souper's stable CPU windows in
       its descriptors while a ROM program changes every mapper control. */
    static uint8_t souper_image[128u + 512u * 1024u];
    static const uint8_t souper_program[] = {
        0xA9u, 0x07u, 0x8Du, 0x03u, 0x80u, /* segment, character and fetch trap */
        0xA9u, 0x06u, 0x8Du, 0x04u, 0x80u, /* video page */
        0xA9u, 0x07u, 0x8Du, 0x05u, 0x80u, /* data page */
        0xA9u, 0x1Fu, 0x8Du, 0xF8u, 0xFFu, /* paged ROM bank */
        0xA9u, 0x5Au, 0x8Du, 0x00u, 0x18u, /* prove the program ran */
        0x4Cu, 0x19u, 0xC0u};
    static const want_span souper[] = {
        SHARED_SPANS,
        {0x4000u, 0x6000u, CART_RAM, 0u, 0u},
        {0xC000u, 0x10000u, ROM, 128u + 512u * 1024u - 0x4000u, RETRO_MEMDESC_CONST}};
    struct retro_game_info souper_game = {0};
    souper_game.data = souper_image;
    souper_game.size = images_a78(souper_image, 3u, 512u * 1024u, 0x1000u, 512u * 1024u);
    uint8_t *fixed = souper_image + 128u + 31u * 16384u;
    memcpy(fixed, souper_program, sizeof souper_program);
    for (unsigned vector = 0u; vector < 3u; vector++) {
        fixed[0x3FFAu + vector * 2u] = 0x00u;
        fixed[0x3FFBu + vector * 2u] = 0xC0u;
    }
    set_var("muhtari_expansion", "off");
    set_var("muhtari_hsc", "off");
    memory_map = NULL;
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    CHECK_EQ_U64(p_load_game(&souper_game), 1u);
    check_map(souper, 7u, souper_image);
    p_run();
    uint8_t *program_ram = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    CHECK(program_ram != NULL);
    if (program_ram != NULL)
        CHECK_EQ_U64(program_ram[0], 0x5Au);
    check_map(souper, 7u, souper_image);
    p_unload_game();
    p_deinit();
    set_var("muhtari_expansion", "auto");
    set_var("muhtari_hsc", "auto");
    stop();
}

static uint16_t souper_trace_crc(const uint8_t mailbox[256])
{
    uint32_t crc = 0xFFFFu;
    for (unsigned i = 16u; i < 256u; i++) {
        crc ^= (uint32_t)mailbox[i] << 8;
        for (unsigned bit = 0u; bit < 8u; bit++)
            crc = ((crc << 1) ^ ((crc & 0x8000u) != 0u ? 0x1021u : 0u)) & 0xFFFFu;
    }
    return (uint16_t)crc;
}

/* The generated ROM writes these independent observations to its system-RAM
   mailbox after reading each CPU mapping boundary. */
static int souper_trace_mailbox(const uint8_t *memory, size_t bytes)
{
    static const uint8_t values[20] = {0u,   0u,   64u,  64u,  224u, 160u, 161u, 162u, 162u, 163u,
                                       163u, 166u, 166u, 167u, 167u, 160u, 161u, 94u,  94u,  224u};
    if (memory == NULL || bytes < 0xB00u)
        return 0;
    const uint8_t *mailbox = memory + 0xA00u;
    uint16_t crc = (uint16_t)((uint16_t)mailbox[8] | ((uint16_t)mailbox[9] << 8));
    if (memcmp(mailbox, "M7DG", 4u) != 0 || mailbox[4] != 1u || mailbox[5] != 0u ||
        mailbox[6] != sizeof values || mailbox[7] != 22u || crc != souper_trace_crc(mailbox))
        return 0;
    for (unsigned i = 0u; i < sizeof values / sizeof values[0]; i++) {
        const uint8_t *record = mailbox + 16u + 4u * i;
        if (record[0] != i + 1u || record[1] != 1u || record[2] != values[i] || record[3] != 0u)
            return 0;
    }
    return 1;
}

/* The module returns XRGB8888 pixels; the owned diagnostic's independent
   MARIA oracle expects color $38 for eight pixels and background $00. */
static int souper_trace_pixels(const unsigned char *pixels, unsigned width, unsigned height)
{
    if (pixels == NULL || width != W || height != 242u)
        return 0;
    const unsigned char *row = pixels + (size_t)17u * W * 4u;
    for (unsigned x = 0u; x < W; x++) {
        uint32_t got = 0u;
        uint8_t index = x < 8u ? 0x38u : 0u;
        uint32_t want = muhtari__palette_rgb_region(index, MUHTARI_REGION_NTSC);
        memcpy(&got, row + (size_t)x * 4u, sizeof got);
        if (got != want)
            return 0;
    }
    return 1;
}

typedef struct {
    unsigned video_width;
    unsigned video_height;
    size_t video_pitch;
    int video_calls;
    int video_null;
    int batch_calls;
    size_t sample_frames;
    size_t batch_frames;
    uint8_t pixels[W * 4u];
    uint8_t mailbox[256];
} souper_trace_frame;

static void souper_trace_observe_frame(souper_trace_frame *observed, bool check_cpu,
                                       bool check_maria)
{
    memset(observed, 0, sizeof *observed);
    video_calls = video_null = 0;
    video_width = video_height = 0u;
    video_pitch = 0u;
    sample_frames = 0u;
    sample_nonzero = 0;
    batch_calls = 0;
    batch_frames = 0u;
    batch_nonzero = 0;
    p_run();
    CHECK_EQ_U64(video_calls, 1u);
    CHECK_EQ_U64(video_null, 0u);
    CHECK_EQ_U64(video_width, W);
    CHECK_EQ_U64(video_height, 242u);
    CHECK(video_pitch >= (size_t)W * 4u);
    if (check_maria)
        CHECK(souper_trace_pixels(frame, video_width, video_height));

    const uint8_t *memory = (const uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    size_t bytes = p_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    CHECK_EQ_U64(bytes, 4096u);
    if (check_cpu)
        CHECK(souper_trace_mailbox(memory, bytes));
    if (memory != NULL && bytes >= 0xB00u)
        memcpy(observed->mailbox, memory + 0xA00u, sizeof observed->mailbox);
    memcpy(observed->pixels, frame + (size_t)17u * W * 4u, sizeof observed->pixels);
    observed->video_width = video_width;
    observed->video_height = video_height;
    observed->video_pitch = video_pitch;
    observed->video_calls = video_calls;
    observed->video_null = video_null;
    observed->batch_calls = batch_calls;
    observed->sample_frames = sample_frames;
    observed->batch_frames = batch_frames;
}

/* Runs the generated CPU/MARIA diagnostic through the runtime-loaded module,
   not the observer that compiles libretro.c into its own executable. */
static void case_souper_trace(void)
{
    souper_trace_frame first_six[6], uninterrupted[6], restored[6];
    uint8_t *checkpoint = NULL, *oversize = NULL, *after_refusal = NULL, *corrupt = NULL;
    uint8_t *final_state = NULL, *replayed_state = NULL;
    uint8_t *fault_pixels = NULL;
    size_t state_bytes = 0u;

    set_var("muhtari_region", "ntsc");
    set_var("muhtari_expansion", "off");
    set_var("muhtari_hsc", "off");
    pad[0] = 0u;
    pad[1] = 0u;
    rgb565 = 0;
    memset(frame, 0, sizeof frame);
    video_calls = video_null = 0;
    video_width = video_height = 0u;
    video_pitch = 0u;
    start(0);
    p_set_controller_port_device(0u, RETRO_DEVICE_JOYPAD);
    p_set_controller_port_device(1u, RETRO_DEVICE_JOYPAD);

    for (unsigned i = 0u; i < 6u; i++) {
        souper_trace_observe_frame(&first_six[i], i == 5u, i >= 4u);
    }

    const uint8_t *memory = (const uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    size_t memory_bytes = p_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    CHECK(souper_trace_mailbox(memory, memory_bytes));

    state_bytes = p_serialize_size();
    CHECK(state_bytes > 0u && state_bytes <= TEST_STATE_MAX_BYTES);
    if (state_bytes == 0u || state_bytes > TEST_STATE_MAX_BYTES) {
        CHECK(0);
        stop();
        set_var("muhtari_region", "auto");
        set_var("muhtari_expansion", "auto");
        set_var("muhtari_hsc", "auto");
        return;
    }
    checkpoint = (uint8_t *)malloc(state_bytes);
    oversize = (uint8_t *)malloc(state_bytes + 1u);
    after_refusal = (uint8_t *)malloc(state_bytes);
    corrupt = (uint8_t *)malloc(state_bytes);
    final_state = (uint8_t *)malloc(state_bytes);
    replayed_state = (uint8_t *)malloc(state_bytes);
    CHECK(checkpoint != NULL && oversize != NULL && after_refusal != NULL && corrupt != NULL &&
          final_state != NULL && replayed_state != NULL);
    if (checkpoint == NULL || oversize == NULL || after_refusal == NULL || corrupt == NULL ||
        final_state == NULL || replayed_state == NULL) {
        free(checkpoint);
        free(oversize);
        free(after_refusal);
        free(corrupt);
        free(final_state);
        free(replayed_state);
        stop();
        set_var("muhtari_region", "auto");
        set_var("muhtari_expansion", "auto");
        set_var("muhtari_hsc", "auto");
        return;
    }
    CHECK(p_serialize(checkpoint, state_bytes));
    CHECK_EQ_U64(checkpoint[8], 3u);
    CHECK_EQ_U64(checkpoint[20], 8u);

    /* Every malformed snapshot must preserve the exact midpoint state. */
    CHECK(!p_unserialize(NULL, state_bytes));
    CHECK(p_serialize(after_refusal, state_bytes));
    CHECK(memcmp(after_refusal, checkpoint, state_bytes) == 0);
    CHECK(!p_unserialize(checkpoint, state_bytes - 1u));
    CHECK(p_serialize(after_refusal, state_bytes));
    CHECK(memcmp(after_refusal, checkpoint, state_bytes) == 0);
    memcpy(oversize, checkpoint, state_bytes);
    CHECK(!p_unserialize(oversize, state_bytes + 1u));
    CHECK(p_serialize(after_refusal, state_bytes));
    CHECK(memcmp(after_refusal, checkpoint, state_bytes) == 0);
    memcpy(corrupt, checkpoint, state_bytes);
    corrupt[state_bytes - 1u] ^= 1u;
    CHECK(!p_unserialize(corrupt, state_bytes));
    CHECK(p_serialize(after_refusal, state_bytes));
    CHECK(memcmp(after_refusal, checkpoint, state_bytes) == 0);

    for (unsigned i = 0u; i < 6u; i++)
        souper_trace_observe_frame(&uninterrupted[i], true, true);
    CHECK(p_serialize(final_state, state_bytes));

    CHECK(p_unserialize(checkpoint, state_bytes));
    for (unsigned i = 0u; i < 6u; i++) {
        souper_trace_observe_frame(&restored[i], true, true);
        CHECK(memcmp(&restored[i], &uninterrupted[i], sizeof restored[i]) == 0);
    }
    CHECK(p_serialize(replayed_state, state_bytes));
    CHECK(memcmp(replayed_state, final_state, state_bytes) == 0);

    /* Fault the independent judges using copies of actual loaded-module output. */
    uint8_t fault_ram[0xB00u] = {0};
    uint8_t *fault_mailbox = fault_ram + 0xA00u;
    memcpy(fault_mailbox, uninterrupted[5].mailbox, sizeof uninterrupted[5].mailbox);
    fault_mailbox[16u + 4u * 2u + 2u] ^= 1u;
    uint16_t fault_crc = souper_trace_crc(fault_mailbox);
    fault_mailbox[8] = (uint8_t)fault_crc;
    fault_mailbox[9] = (uint8_t)(fault_crc >> 8);
    CHECK((uint16_t)((uint16_t)fault_mailbox[8] | ((uint16_t)fault_mailbox[9] << 8)) == fault_crc);
    CHECK(!souper_trace_mailbox(fault_ram, sizeof fault_ram));
    CHECK(souper_trace_mailbox(memory, memory_bytes));

    size_t frame_bytes = (size_t)W * 242u * 4u;
    fault_pixels = (uint8_t *)malloc(frame_bytes);
    CHECK(fault_pixels != NULL);
    if (fault_pixels != NULL) {
        memcpy(fault_pixels, frame, frame_bytes);
        uint32_t wrong_pixel = muhtari__palette_rgb_region(0u, MUHTARI_REGION_NTSC);
        memcpy(fault_pixels + ((size_t)17u * W) * 4u, &wrong_pixel, sizeof wrong_pixel);
        CHECK(!souper_trace_pixels(fault_pixels, W, 242u));
        CHECK(souper_trace_pixels(frame, W, 242u));
    }

    stop();
    free(checkpoint);
    free(oversize);
    free(after_refusal);
    free(corrupt);
    free(final_state);
    free(replayed_state);
    free(fault_pixels);
    set_var("muhtari_region", "auto");
    set_var("muhtari_expansion", "auto");
    set_var("muhtari_hsc", "auto");
}

/* Restore through the module's public memory interface before any run. */
static void battery_pin(uint8_t *code, size_t *n, unsigned port, bool scl, bool sda)
{
    uint8_t shift = port == 0u ? 4u : 0u;
    code[(*n)++] = 0xA9u;
    code[(*n)++] = (uint8_t)(((scl ? 8u : 0u) | (sda ? 4u : 0u)) << shift);
    code[(*n)++] = 0x8Du;
    code[(*n)++] = 0x80u;
    code[(*n)++] = 0x02u;
}

static void battery_send(uint8_t *code, size_t *n, unsigned port, uint8_t value)
{
    for (unsigned bit = 0u; bit < 8u; bit++) {
        bool high = (value & (0x80u >> bit)) != 0u;
        battery_pin(code, n, port, false, high);
        battery_pin(code, n, port, true, high);
        battery_pin(code, n, port, false, high);
    }
    battery_pin(code, n, port, false, true);
    battery_pin(code, n, port, true, true);
    battery_pin(code, n, port, false, true);
}

/* Owned CPU program performs a random EEPROM read and stores all eight
   sampled SDA bits separately, so the host's expectation is independent. */
static void battery_read_program(uint8_t *code, unsigned port)
{
    size_t n = 0u;
    uint8_t mask = port == 0u ? 0xC0u : 0x0Cu;
    code[n++] = 0xA9u;
    code[n++] = mask;
    code[n++] = 0x8Du;
    code[n++] = 0x81u;
    code[n++] = 0x02u;
    battery_pin(code, &n, port, true, true);
    battery_pin(code, &n, port, true, false);
    battery_pin(code, &n, port, false, false);
    battery_send(code, &n, port, 0xA0u);
    battery_send(code, &n, port, 0u);
    battery_send(code, &n, port, 0u);
    battery_pin(code, &n, port, true, true);
    battery_pin(code, &n, port, true, false);
    battery_pin(code, &n, port, false, false);
    battery_send(code, &n, port, 0xA1u);
    for (unsigned bit = 0u; bit < 8u; bit++) {
        battery_pin(code, &n, port, true, true);
        code[n++] = 0xADu;
        code[n++] = 0x80u;
        code[n++] = 0x02u;
        code[n++] = 0x29u;
        code[n++] = (uint8_t)(port == 0u ? 0x40u : 0x04u);
        code[n++] = 0x8Du;
        code[n++] = (uint8_t)bit;
        code[n++] = 0x18u;
        battery_pin(code, &n, port, false, true);
    }
    battery_pin(code, &n, port, true, true);
    battery_pin(code, &n, port, false, false);
    battery_pin(code, &n, port, true, false);
    battery_pin(code, &n, port, true, true);
    code[n++] = 0x02u;
    CHECK(n < 4090u);
}

static void expansion_selection(void)
{
    static uint8_t image[128u + 106496u];
    static const uint8_t program[] = {0xA9, 0x08, 0x8D, 0x70, 0x04, 0xAD, 0x00, 0x10,
                                      0x8D, 0x00, 0x18, 0xEE, 0x00, 0x10, 0x02};
    static const char *const choices[] = {"auto", "off", "xboard", "xm", "unknown", NULL};
    static const char *const modes[] = {"auto", "on", "off"};
    struct retro_game_info game = {0};
    game.data = image;
    p_set_environment(env);
    for (unsigned raw = 0u; raw < 3u; raw++) {
        game.size = images_linear(image, 4u, 4096u);
        image[63] = (uint8_t)raw;
        memcpy(image + 128u, program, sizeof program);
        for (unsigned choice = 0u; choice < 6u; choice++) {
            for (unsigned hsc = 0u; hsc < 3u; hsc++) {
                set_var("muhtari_expansion", choices[choice]);
                set_var("muhtari_hsc", modes[hsc]);
                unsigned before = message_calls;
                log_used = 0u;
                log_text[0] = '\0';
                CHECK(p_load_game(&game));
                bool xm = choice == 3u || ((choice == 0u || choice >= 4u) && raw != 0u);
                bool attached = hsc == 1u || (hsc == 0u && xm);
                uint8_t *save = p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), attached ? 2048u : 0u);
                CHECK((save != NULL) == attached);
                CHECK(strstr(log_text, xm             ? "effective expansion xm"
                                       : choice == 2u ? "effective expansion xboard"
                                                      : "effective expansion off") != NULL);
                if (raw == 2u)
                    CHECK(strstr(log_text, "xm_value") != NULL);
                CHECK_EQ_U64(message_calls, before + (attached ? 1u : 0u));
                if (save != NULL) {
                    save[0] = 0x42u;
                    p_run();
                    CHECK_EQ_U64(((uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM))[0], 0x42u);
                    CHECK_EQ_U64(save[0], 0x43u);
                    before = message_calls;
                    /* Same effective topology does not need reload; changing
                       only the expansion does, even with explicit HSC On. */
                    set_var("muhtari_hsc", "on");
                    set_var("muhtari_expansion", xm ? "xm" : choices[choice]);
                    p_run();
                    CHECK_EQ_U64(message_calls, before);
                    set_var("muhtari_expansion", xm ? "off" : "xm");
                    p_run();
                    CHECK_EQ_U64(message_calls, before + 1u);
                    CHECK(strstr(message, "reload") != NULL);
                    p_run();
                    CHECK_EQ_U64(message_calls, before + 1u);
                    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
                    CHECK_EQ_U64(save[0], 0x43u);
                }
                p_unload_game();
                CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
            }
        }
    }
    game.size = images_bankset(image, 52u, 0u);
    set_var("muhtari_hsc", "auto");
    set_var("muhtari_expansion", "xm");
    CHECK(!p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    set_var("muhtari_hsc", "off");
    CHECK(p_load_game(&game));
    p_unload_game();
    for (unsigned bit = 0u; bit < 3u; bit++) {
        static const char *const names[] = {"ym2151", "covox", "adpcm"};
        game.size = images_linear(image, 4u, 4096u);
        image[67] = (uint8_t)(8u << bit);
        for (unsigned off = 0u; off < 2u; off++) {
            set_var("muhtari_expansion", off ? "off" : "auto");
            log_used = 0u;
            log_text[0] = '\0';
            CHECK(!p_load_game(&game));
            CHECK(strstr(log_text, names[bit]) != NULL);
            CHECK(strstr(message, names[bit]) != NULL);
            CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
        }
    }
    set_var("muhtari_expansion", "auto");
    set_var("muhtari_hsc", "auto");
    stop();
}

static void case_battery(void)
{
    static uint8_t image[128u + 4096u];
    static const uint8_t program[] = {0xAD, 0x00, 0x10, 0x8D, 0x00, 0x18, 0xEE, 0x00, 0x10, 0x02};
    struct retro_game_info game = {0};
    game.data = image;
    game.size = images_linear(image, 3u, 4096u);
    memcpy(image + 128u, program, sizeof program);
    p_set_environment(env);
    p_init();
    set_var("muhtari_hsc", "on");
    CHECK(p_load_game(&game));
    uint8_t *save = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(save != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
    if (save != NULL) {
        save[0] = 0x42u;
        p_run();
        CHECK_EQ_U64(((uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM))[0], 0x42u);
        CHECK_EQ_U64(save[0], 0x43u);
        p_reset();
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
        CHECK_EQ_U64(save[0], 0x43u);
    }
    p_unload_game();
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    CHECK(p_load_game(NULL));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    stop();
    set_var("muhtari_hsc", "auto");
    expansion_selection();
}

/* Late storage changes cannot replace or reinterpret the published span. */
static void case_battery_order(void)
{
    static uint8_t image[128u + 4096u];
    struct retro_game_info game = {0};
    game.data = image;
    game.size = images_linear(image, 3u, 4096u);
    image[128u] = 0x02u;
    for (unsigned hsc = 0u; hsc < 2u; hsc++) {
        for (unsigned serial = 0u; serial < 3u; serial++) {
            for (unsigned port = 0u; port < 2u; port++) {
                set_var("muhtari_hsc", hsc ? "on" : "off");
                set_var("muhtari_battery_port1", "auto");
                set_var("muhtari_battery_port2", "auto");
                p_set_environment(env);
                p_init();
                if (serial != 0u)
                    p_set_controller_port_device(
                        port, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, serial + 1u));
                if (serial != 0u)
                    battery_read_program(image + 128u, port);
                else
                    image[128u] = 0x02u;
                CHECK(p_load_game(&game));
                size_t bytes = (hsc ? 2048u : 0u) + (serial ? 32768u : 0u);
                uint8_t *save = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), bytes);
                CHECK((save == NULL) == (bytes == 0u));
                if (save != NULL)
                    for (size_t i = 0u; i < bytes; i++)
                        save[i] = (uint8_t)(i * 11u + 3u);
                if (serial != 0u) {
                    size_t offset = hsc ? 2048u : 0u;
                    save[offset] = 0xA6u;
                    p_run();
                    const uint8_t *ram =
                        (const uint8_t *)p_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
                    for (unsigned bit = 0u; bit < 8u; bit++)
                        CHECK_EQ_U64(ram[bit], (0xA6u & (0x80u >> bit)) != 0u
                                                   ? (port == 0u ? 0x40u : 0x04u)
                                                   : 0u);
                    save[offset] = (uint8_t)(offset * 11u + 3u);
                }
                unsigned before = message_calls;
                if (serial != 0u) {
                    p_set_controller_port_device(port, RETRO_DEVICE_JOYPAD);
                    p_run();
                    CHECK_EQ_U64(message_calls, before);
                }
                p_set_controller_port_device(
                    port,
                    serial ? RETRO_DEVICE_NONE : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2));
                p_run();
                CHECK_EQ_U64(message_calls, before + 1u);
                CHECK(strstr(message, "reload") != NULL);
                p_run();
                CHECK_EQ_U64(message_calls, before + 1u);
                set_var("muhtari_hsc", hsc ? "off" : "on");
                p_run();
                CHECK_EQ_U64(message_calls, before + 2u);
                p_reset();
                CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == save);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), bytes);
                if (save != NULL)
                    for (size_t i = 0u; i < bytes; i++)
                        CHECK_EQ_U64(save[i], (uint8_t)(i * 11u + 3u));
                stop();
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
            }
        }
    }
    image[58] = 3u;
    image[128u] = 0x02u;
    set_var("muhtari_hsc", "auto");
    for (unsigned suppress = 0u; suppress < 2u; suppress++) {
        p_set_environment(env);
        set_var("muhtari_battery_port2", suppress ? "none" : "auto");
        CHECK(p_load_game(&game));
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), suppress ? 2048u : 34816u);
        stop();
    }
    /* Explicit option wins over a contradictory pre-load controller setter. */
    p_set_environment(env);
    p_set_controller_port_device(0u, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 3));
    set_var("muhtari_battery_port1", "savekey");
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 34816u);
    stop();
    p_set_environment(env);
    set_var("muhtari_battery_port2", "atarivox");
    CHECK(!p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    stop();
    set_var("muhtari_hsc", "auto");
    set_var("muhtari_battery_port1", "auto");
    set_var("muhtari_battery_port2", "auto");
}

static void hsc_firmware_profile(const char *dir, unsigned profile)
{
    static uint8_t image[128u + 4096u];
    struct retro_game_info game = {0};
    game.data = image;
    game.size = images_linear(image, 3u, 4096u);
    image[128u] = 0x02u;
    set_var("muhtari_hsc", profile == 0u ? "on" : "auto");
    set_var("muhtari_expansion", profile == 2u ? "xm" : "auto");
    image[63] = profile == 1u ? 1u : 0u;
    system_dir = dir;
    p_set_environment(env);
    unsigned before = message_calls;
    CHECK(p_load_game(&game));
    CHECK_EQ_U64(message_calls, before + 1u);
    CHECK(strstr(message, "stub") != NULL);
    uint64_t flags;
    uint8_t *save = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    for (uint32_t i = 0u; i < 2048u; i++) {
        CHECK(resolve(0x1000u + i, &flags) == (profile == 0u ? save + i : NULL));
        CHECK_EQ_U64(flags, 0u);
    }
    for (uint32_t i = 0u; i < 4096u; i++) {
        const uint8_t *rom = resolve(0x3000u + i, &flags);
        CHECK((rom != NULL) == (profile == 0u));
        if (rom != NULL)
            CHECK_EQ_U64(*rom, i == 0x900u                              ? 0xC6u
                               : i == 0x904u                            ? 0xFEu
                               : i >= 0xFEBu && (i - 0xFEBu) % 3u == 0u ? 0x60u
                                                                        : 0xFFu);
        CHECK_EQ_U64(flags, profile == 0u ? RETRO_MEMDESC_CONST : 0u);
    }
    stop();
    char path[4096];
    CHECK(snprintf(path, sizeof path, "%s/highscre.bin", dir) > 0);
    static uint8_t firmware[4097];
    for (size_t i = 0u; i < sizeof firmware; i++)
        firmware[i] = (uint8_t)(i * 19u + (i >> 8));
    for (unsigned test = 0u; test < 5u; test++) {
        size_t bytes = test == 0u ? 4095u : test == 1u ? 4097u : 4096u;
        firmware[0x900u] = test == 2u ? 0xC6u : 0x17u;
        firmware[0x904u] = test == 2u ? 0xFEu : 0x39u;
        FILE *f = fopen(path, "wb");
        CHECK(f != NULL);
        if (f == NULL)
            break;
        CHECK_EQ_U64(fwrite(firmware, 1u, bytes, f), bytes);
        CHECK_EQ_U64(fclose(f), 0u);
        p_set_environment(env);
        set_var("muhtari_boot", test == 4u ? "bios" : "fast");
        before = message_calls;
        CHECK_EQ_U64(p_load_game(&game), test >= 2u);
        CHECK_EQ_U64(remove(path), 0u);
        if (test >= 2u) {
            CHECK(message_calls > before);
            CHECK(strstr(message, "unknown identity") != NULL);
            CHECK((strstr(message, "missing signatures") != NULL) == (test != 2u));
            for (uint32_t i = 0u; i < 4096u; i++) {
                const uint8_t *rom = resolve(0x3000u + i, &flags);
                CHECK((rom != NULL) == (profile == 0u));
                if (rom != NULL)
                    CHECK_EQ_U64(*rom, firmware[i]);
                CHECK_EQ_U64(flags, profile == 0u ? RETRO_MEMDESC_CONST : 0u);
            }
            p_reset();
            if (profile == 0u)
                CHECK_EQ_U64(*resolve(0x3000u, &flags), firmware[0]);
            else
                CHECK(resolve(0x3000u, &flags) == NULL);
        } else {
            CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
        }
        stop();
    }
    system_dir = NULL;
    set_var("muhtari_boot", "fast");
    set_var("muhtari_hsc", "auto");
    set_var("muhtari_expansion", "auto");
}

static void case_hsc_firmware(const char *dir)
{
    for (unsigned profile = 0u; profile < 3u; profile++)
        hsc_firmware_profile(dir, profile);
    /* A malformed optional file is irrelevant when HSC is effectively Off. */
    char path[4096];
    CHECK(snprintf(path, sizeof path, "%s/highscre.bin", dir) > 0);
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        CHECK_EQ_U64(fputc(0x64, f), 0x64);
        CHECK_EQ_U64(fclose(f), 0u);
    }
    static uint8_t image[128u + 4096u];
    struct retro_game_info game = {0};
    game.data = image;
    game.size = images_linear(image, 4u, 4096u);
    image[63] = 1u;
    image[128] = 0x02;
    system_dir = dir;
    p_set_environment(env);
    set_var("muhtari_hsc", "off");
    CHECK(p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    unsigned before = message_calls;
    p_run();
    CHECK_EQ_U64(message_calls, before);
    p_unload_game();
    set_var("muhtari_hsc", "auto");
    CHECK(!p_load_game(&game));
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    CHECK_EQ_U64(remove(path), 0u);
    CHECK(p_load_game(&game));
    before = message_calls;
    p_run();
    CHECK_EQ_U64(message_calls, before);
    stop();
    system_dir = NULL;
}

static void case_audio(void)
{
    muhtari_config cfg = {0};
    cfg.size = sizeof cfg;
    cfg.allocator.alloc = host_alloc;
    cfg.allocator.free = host_free;
    muhtari *m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), 0);
    muhtari_media media = {0};
    media.size = sizeof media;
    media.image = files[0];
    media.image_size = file_sizes[0];
    muhtari__sha256 hash;
    muhtari__sha256_init(&hash);
    unsigned nonzero = 0;
    for (unsigned mode = 0; mode < 5u; mode++) {
        start(0);
        CHECK_EQ_U64(muhtari_load(m, &media), 0);
        checking_audio = 1;
        for (unsigned n = 0; n < 60u; n++) {
            if (n == 30u) {
                p_reset();
                CHECK_EQ_U64(muhtari_power_cycle(m), 0);
            }
            muhtari_input in = {0};
            in.size = sizeof in;
            in.buttons[0] = MUHTARI_BUTTON_1 | MUHTARI_BUTTON_2;
            CHECK_EQ_U64(muhtari_set_input(m, &in), 0);
            pad[0] =
                (uint16_t)((1u << RETRO_DEVICE_ID_JOYPAD_B) | (1u << RETRO_DEVICE_ID_JOYPAD_A));
            muhtari_frame io = {0};
            io.size = sizeof io;
            io.audio = expected_audio;
            io.audio_capacity = 801;
            CHECK_EQ_U64(muhtari_run_frame(m, &io), 0);
            expected_count = io.audio_count;
            if (n == 0u || n == 30u)
                CHECK_EQ_U64(expected_count, 54u);
            int none = mode == 3u || (mode == 4u && n < 10u);
            int use_batch = !none && mode != 2u;
            p_set_audio_sample(none || mode == 0u ? NULL : sample);
            p_set_audio_sample_batch(use_batch ? batch : NULL);
            audio_position = 0;
            batch_frames = sample_frames = 0;
            p_run();
            CHECK_EQ_U64(audio_position, none ? 0u : expected_count);
            CHECK_EQ_U64(batch_frames, use_batch ? expected_count : 0u);
            CHECK_EQ_U64(sample_frames, !none && !use_batch ? expected_count : 0u);
            if (mode == 0u && n < 30u)
                for (uint32_t j = 0; j < expected_count; j++) {
                    uint16_t bits = (uint16_t)expected_audio[j];
                    uint8_t bytes[2] = {(uint8_t)bits, (uint8_t)(bits >> 8)};
                    muhtari__sha256_update(&hash, bytes, 2);
                    nonzero += expected_audio[j] != 0;
                }
        }
        checking_audio = 0;
        stop();
    }
    CHECK(nonzero > 0u);
    uint8_t digest[32];
    char hex[65];
    muhtari__sha256_final(&hash, digest);
    muhtari__sha256_hex(digest, hex);
    printf("audio_pcm_sha256 %s\n", hex);
    muhtari_destroy(m);
}

static void check_ym_public_numbers(unsigned region)
{
    static uint8_t video_bytes[W * 292u];
    static int16_t audio_samples[962u];
    static uint8_t first_video[W * 292u];
    static int16_t first_audio[962u];
    muhtari_config config = {0};
    muhtari *machine = NULL;
    muhtari_media media = {0};
    config.size = (uint32_t)sizeof config;
    config.allocator.alloc = host_alloc;
    config.allocator.free = host_free;
    CHECK_EQ_U64(muhtari_create(&config, &machine), MUHTARI_STATUS_OK);
    if (machine == NULL)
        return;
    media.size = (uint32_t)sizeof media;
    media.image = files[0];
    media.image_size = file_sizes[0];
    media.expansion = MUHTARI_EXPANSION_XM;
    media.region = region == RETRO_REGION_PAL ? MUHTARI_REGION_PAL : MUHTARI_REGION_NTSC;
    CHECK_EQ_U64(muhtari_load(machine, &media), MUHTARI_STATUS_OK);

    int16_t minimum = INT16_MAX;
    int16_t maximum = INT16_MIN;
    uint64_t nonzero = 0u;
    size_t total = 0u;
    uint32_t height = region == RETRO_REGION_PAL ? 292u : 242u;
    for (unsigned frame_index = 0u; frame_index < 6u; frame_index++) {
        muhtari_frame frame_io = {0};
        frame_io.size = (uint32_t)sizeof frame_io;
        frame_io.video = video_bytes;
        frame_io.video_pitch = W;
        frame_io.audio = audio_samples;
        frame_io.audio_capacity = (uint32_t)(sizeof audio_samples / sizeof audio_samples[0]);
        CHECK_EQ_U64(muhtari_run_frame(machine, &frame_io), MUHTARI_STATUS_OK);
        uint32_t expected_frame_count =
            frame_index == 0u ? (region == RETRO_REGION_PAL ? 960u : 54u)
                              : (region == RETRO_REGION_PAL ? 961u + (frame_index & 1u)
                                 : frame_index <= 2u        ? 801u
                                                            : 800u + ((frame_index + 1u) & 1u));
        if (frame_io.audio_count != expected_frame_count)
            fprintf(stderr, "%s YM frame %u sample count: %u (expected %u)\n",
                    region == RETRO_REGION_PAL ? "pal" : "ntsc", frame_index, frame_io.audio_count,
                    expected_frame_count);
        CHECK(frame_io.audio_count == expected_frame_count);
        total += frame_io.audio_count;
        for (uint32_t i = 0u; i < frame_io.audio_count; i++) {
            int16_t sample_value = audio_samples[i];
            if (sample_value < minimum)
                minimum = sample_value;
            if (sample_value > maximum)
                maximum = sample_value;
            nonzero += sample_value != 0;
        }
        if (frame_index == 0u) {
            memcpy(first_video, video_bytes, W * height);
            memcpy(first_audio, audio_samples, frame_io.audio_count * sizeof audio_samples[0]);
        }
    }
    CHECK(total == (region == RETRO_REGION_PAL ? 5768u : 4057u));
    CHECK(minimum < 0 && maximum > 0 && nonzero != 0u);

    muhtari_span ram = {0};
    ram.size = (uint32_t)sizeof ram;
    CHECK_EQ_U64(muhtari_get_memory(machine, MUHTARI_MEMORY_SYSTEM_RAM, &ram), MUHTARI_STATUS_OK);
    CHECK(ram.data != NULL && ram.bytes >= 0xB00u);
    if (ram.data != NULL && ram.bytes >= 0xB00u) {
        const uint8_t *mailbox = ram.data + 0xA00u;
        CHECK_EQ_U64(mailbox[0], 0x80u);
        CHECK_EQ_U64(mailbox[1], 0x01u);
        CHECK(mailbox[2] != 0u);
        CHECK_EQ_U64(mailbox[3], 0x02u);
    }
    CHECK_EQ_U64(muhtari_power_cycle(machine), MUHTARI_STATUS_OK);
    muhtari_frame after_reset = {0};
    after_reset.size = (uint32_t)sizeof after_reset;
    after_reset.video = video_bytes;
    after_reset.video_pitch = W;
    after_reset.audio = audio_samples;
    after_reset.audio_capacity = (uint32_t)(sizeof audio_samples / sizeof audio_samples[0]);
    CHECK_EQ_U64(muhtari_run_frame(machine, &after_reset), MUHTARI_STATUS_OK);
    CHECK(after_reset.audio_count == (region == RETRO_REGION_PAL ? 960u : 54u));
    CHECK(memcmp(video_bytes, first_video, W * height) == 0);
    CHECK(memcmp(audio_samples, first_audio, after_reset.audio_count * sizeof audio_samples[0]) ==
          0);
    muhtari_destroy(machine);
}

static void set_ym_reference_input(muhtari *machine)
{
    muhtari_input_ex input = {0};
    input.size = (uint32_t)sizeof input;
    for (unsigned port = 0u; port < 2u; port++)
        input.port[port].device = muhtari__ports_device(machine, port);
    CHECK_EQ_U64(muhtari_set_input_ex(machine, &input), MUHTARI_STATUS_OK);
}

static void case_ym(void)
{
    muhtari_cart_info cart = {0};
    cart.size = (uint32_t)sizeof cart;
    CHECK_EQ_U64(muhtari_probe(files[0], file_sizes[0], &cart), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(cart.a78_xm, 1u);
    CHECK_EQ_U64(cart.a78_audio, 0x08u);
    CHECK_EQ_U64(cart.a78_irq, 0x04u);

    for (unsigned region_index = 0u; region_index < 2u; region_index++) {
        unsigned region = region_index == 0u ? RETRO_REGION_NTSC : RETRO_REGION_PAL;
        const char *region_name = region == RETRO_REGION_PAL ? "pal" : "ntsc";
        uint32_t native_region =
            region == RETRO_REGION_PAL ? MUHTARI_REGION_PAL : MUHTARI_REGION_NTSC;
        unsigned height = region == RETRO_REGION_PAL ? 292u : 242u;
        check_ym_public_numbers(region);

        set_var("muhtari_region", region_name);
        set_var("muhtari_expansion", "xm");
        p_set_controller_port_device(0u, RETRO_DEVICE_JOYPAD);
        p_set_controller_port_device(1u, RETRO_DEVICE_JOYPAD);
        start(0);
        session_av(region);

        muhtari_config config = {0};
        muhtari *reference = NULL;
        config.size = (uint32_t)sizeof config;
        config.allocator.alloc = host_alloc;
        config.allocator.free = host_free;
        CHECK_EQ_U64(muhtari_create(&config, &reference), MUHTARI_STATUS_OK);
        if (reference == NULL) {
            stop();
            continue;
        }
        muhtari_media media = {0};
        media.size = (uint32_t)sizeof media;
        media.image = files[0];
        media.image_size = file_sizes[0];
        media.expansion = MUHTARI_EXPANSION_XM;
        media.region = native_region;
        CHECK_EQ_U64(muhtari_load(reference, &media), MUHTARI_STATUS_OK);

        uint8_t first_frame[W * 292u * 4u];
        int16_t first_audio_frame[962u];
        size_t first_frame_bytes = (size_t)W * height * 4u;
        size_t first_audio_count = 0u;
        for (unsigned frame_index = 0u; frame_index < 4u; frame_index++) {
            unsigned before_polls = poll_calls;
            set_ym_reference_input(reference);
            session_frame(reference, height, native_region, frame_index);
            CHECK_EQ_U64(poll_calls, before_polls + 1u);
            if (frame_index == 0u) {
                memcpy(first_frame, frame, first_frame_bytes);
                first_audio_count = sample_frames + batch_frames;
                memcpy(first_audio_frame, expected_audio,
                       first_audio_count * sizeof first_audio_frame[0]);
            }
        }

        size_t state_bytes = muhtari_state_size(reference);
        CHECK(state_bytes > 0u && p_serialize_size() == state_bytes);
        uint8_t *saved = (uint8_t *)malloc(state_bytes);
        uint8_t *module_state = (uint8_t *)malloc(state_bytes);
        uint8_t *oversize = (uint8_t *)malloc(state_bytes + 16u);
        uint8_t *invalid = (uint8_t *)malloc(state_bytes);
        uint8_t *after_invalid = (uint8_t *)malloc(state_bytes);
        CHECK(saved != NULL && module_state != NULL && oversize != NULL && invalid != NULL &&
              after_invalid != NULL);
        if (saved != NULL && module_state != NULL && oversize != NULL && invalid != NULL &&
            after_invalid != NULL) {
            CHECK_EQ_U64(muhtari_save_state(reference, saved, state_bytes), MUHTARI_STATUS_OK);
            CHECK(p_serialize(module_state, state_bytes));
            CHECK(memcmp(saved, module_state, state_bytes) == 0);
            memset(oversize, 0xA5, state_bytes + 16u);
            CHECK(p_serialize(oversize, state_bytes + 16u));
            CHECK(memcmp(oversize, saved, state_bytes) == 0);
            for (size_t i = state_bytes; i < state_bytes + 16u; i++)
                CHECK_EQ_U64(oversize[i], 0xA5u);

            memcpy(invalid, saved, state_bytes);
            invalid[state_bytes - 1u] ^= 1u;
            CHECK(!p_unserialize(invalid, state_bytes));
            CHECK(p_serialize(after_invalid, state_bytes));
            CHECK(memcmp(after_invalid, saved, state_bytes) == 0);

            uint8_t *refusal = (uint8_t *)malloc(file_sizes[0]);
            CHECK(refusal != NULL);
            if (refusal != NULL) {
                static const uint8_t audio_requests[] = {0x18u, 0x28u, 0x0cu, 0x08u};
                for (unsigned bad = 0u; bad < sizeof audio_requests; bad++) {
                    memcpy(refusal, files[0], file_sizes[0]);
                    refusal[67] = audio_requests[bad];
                    if (audio_requests[bad] == 0x08u)
                        refusal[64] = 4u; /* Souper retains metadata on probe refusal. */
                    struct retro_game_info rejected = {0};
                    rejected.data = refusal;
                    rejected.size = file_sizes[0];
                    CHECK(!p_load_game(&rejected));
                    CHECK_EQ_U64(p_serialize_size(), state_bytes);
                    if (p_serialize_size() == state_bytes) {
                        CHECK(p_serialize(after_invalid, state_bytes));
                        CHECK(memcmp(after_invalid, saved, state_bytes) == 0);
                    } else {
                        /* Isolate each failure in a broken implementation. */
                        struct retro_game_info original = {0};
                        original.data = files[0];
                        original.size = file_sizes[0];
                        CHECK(p_load_game(&original));
                        CHECK(p_unserialize(saved, state_bytes));
                    }
                }
                /* YM + POKEY $4000 with XM now reloads: the one-chip pair is
                   accepted, XM save memory attaches, a frame runs and no
                   unsupported-configuration message is emitted. */
                memcpy(refusal, files[0], file_sizes[0]);
                refusal[58] = 0u; /* drop the persistent SaveKey for a 2 KiB HSC save */
                refusal[67] = 0x0du;
                struct retro_game_info pair = {0};
                pair.data = refusal;
                pair.size = file_sizes[0];
                message[0] = '\0';
                CHECK(p_load_game(&pair));
                CHECK(strstr(message, "unsupported") == NULL);
                CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
                CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
                p_run();
                CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
                { /* Restore the module to the original content and saved state. */
                    struct retro_game_info original = {0};
                    original.data = files[0];
                    original.size = file_sizes[0];
                    CHECK(p_load_game(&original));
                    CHECK(p_unserialize(saved, state_bytes));
                }
                free(refusal);
            }

            uint8_t next_frame[W * 292u * 4u];
            int16_t next_audio[962u];
            set_ym_reference_input(reference);
            session_frame(reference, height, native_region, 0u);
            memcpy(next_frame, frame, first_frame_bytes);
            size_t next_count = batch_frames + sample_frames;
            memcpy(next_audio, expected_audio, next_count * sizeof next_audio[0]);
            CHECK_EQ_U64(muhtari_load_state(reference, saved, state_bytes), MUHTARI_STATUS_OK);
            CHECK(p_unserialize(saved, state_bytes));
            set_ym_reference_input(reference);
            session_frame(reference, height, native_region, 0u);
            CHECK(memcmp(frame, next_frame, first_frame_bytes) == 0);
            CHECK_EQ_U64(batch_frames + sample_frames, next_count);
            CHECK(memcmp(expected_audio, next_audio, next_count * sizeof next_audio[0]) == 0);
        }
        free(saved);
        free(module_state);
        free(oversize);
        free(invalid);
        free(after_invalid);

        p_reset();
        CHECK_EQ_U64(muhtari_power_cycle(reference), MUHTARI_STATUS_OK);
        set_ym_reference_input(reference);
        session_frame(reference, height, native_region, 0u);
        CHECK(memcmp(frame, first_frame, first_frame_bytes) == 0);
        CHECK_EQ_U64(batch_frames + sample_frames, first_audio_count);
        CHECK(memcmp(expected_audio, first_audio_frame,
                     first_audio_count * sizeof first_audio_frame[0]) == 0);

        muhtari_destroy(reference);
        stop();
    }
    set_var("muhtari_region", "auto");
    set_var("muhtari_expansion", "auto");
}

/* YM + $4000 + XM is the one-chip pair the corrected predicate accepts:
   reload it twice, confirm XM save memory and frame reach, and confirm the
   retained Covox, ADPCM, XM + $0800, no-XM YM and Souper refusals. */
static void case_pair(void)
{
    unsigned char *image = (unsigned char *)malloc(file_sizes[0]);
    CHECK(image != NULL);
    if (image == NULL)
        return;
    memcpy(image, files[0], file_sizes[0]);
    image[58] = 0u;    /* No persistent SaveKey: the XM HSC gives a 2 KiB save. */
    image[63] = 1u;    /* XM declared. */
    image[67] = 0x0du; /* YM (8) + cartridge POKEY at $4000 (5). */

    struct retro_game_info game = {0};
    game.data = image;
    game.size = file_sizes[0];
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    set_var("muhtari_expansion", "xm");
    set_var("muhtari_hsc", "auto");

    message[0] = '\0';
    CHECK(p_load_game(&game));
    CHECK(strstr(message, "unsupported") == NULL);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
    video_calls = 0;
    p_run();
    CHECK(video_calls >= 1);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);

    /* A second load replaces the first without a refusal. */
    message[0] = '\0';
    CHECK(p_load_game(&game));
    CHECK(strstr(message, "unsupported") == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
    video_calls = 0;
    p_run();
    CHECK(video_calls >= 1);

    /* Retained refusals: each leaves the pair running with its save memory. */
    static const struct {
        uint8_t audio;
        uint8_t mapper;
        uint8_t xm;
    } refused[] = {{0x18u, 0u, 1u},  /* Covox */
                   {0x28u, 0u, 1u},  /* ADPCM */
                   {0x0cu, 0u, 1u},  /* XM + $0800 */
                   {0x08u, 0u, 0u},  /* YM without XM */
                   {0x08u, 4u, 1u}}; /* Souper probe refusal */
    for (unsigned i = 0u; i < sizeof refused / sizeof refused[0]; i++) {
        memcpy(image, files[0], file_sizes[0]);
        image[58] = 0u;
        image[63] = refused[i].xm;
        image[64] = refused[i].mapper;
        image[67] = refused[i].audio;
        struct retro_game_info rejected = {0};
        rejected.data = image;
        rejected.size = file_sizes[0];
        CHECK(!p_load_game(&rejected));
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) != NULL);
        CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 2048u);
    }

    set_var("muhtari_expansion", "auto");
    set_var("muhtari_hsc", "auto");
    p_unload_game();
    p_deinit();
    free(image);
}

/* A second, independent library instance is the serialization and continuation
   oracle for the module that a frontend actually loads. */
static uint8_t state_reference_native[2][W * 292u];
static int16_t state_reference_audio[2][962u];
static uint32_t state_reference_audio_count[2];
static uint32_t state_device[2];

static void state_library_input(muhtari *m)
{
    muhtari_input_ex in = {0};
    in.size = (uint32_t)sizeof in;
    for (unsigned p = 0u; p < 2u; p++) {
        uint32_t buttons = pad[p];
        in.port[p].device = state_device[p];
        in.port[p].buttons =
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_UP) & 1u) != 0u ? MUHTARI_BUTTON_UP : 0u;
        in.port[p].buttons |=
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_DOWN) & 1u) != 0u ? MUHTARI_BUTTON_DOWN : 0u;
        in.port[p].buttons |=
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_LEFT) & 1u) != 0u ? MUHTARI_BUTTON_LEFT : 0u;
        in.port[p].buttons |=
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_RIGHT) & 1u) != 0u ? MUHTARI_BUTTON_RIGHT : 0u;
        in.port[p].buttons |=
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_B) & 1u) != 0u ? MUHTARI_BUTTON_1 : 0u;
        in.port[p].buttons |=
            ((buttons >> RETRO_DEVICE_ID_JOYPAD_A) & 1u) != 0u ? MUHTARI_BUTTON_2 : 0u;
    }
    CHECK_EQ_U64(muhtari_set_input_ex(m, &in), MUHTARI_STATUS_OK);
}

static void state_check_battery(muhtari *m, const void *module_battery)
{
    muhtari_battery_info battery_info = {0};
    battery_info.size = (uint32_t)sizeof battery_info;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery_info), MUHTARI_STATUS_OK);
    uint8_t *live = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(live == module_battery);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), battery_info.bytes);
    CHECK((live == NULL) == (battery_info.data == NULL));
    if (live != NULL && battery_info.data != NULL)
        CHECK(memcmp(live, battery_info.data, battery_info.bytes) == 0);
}

static void state_frame(muhtari *m, uint32_t buttons, int reference_slot, bool capture)
{
    static uint8_t native[W * 292u];
    muhtari_frame io = {0};
    muhtari_info info = {0};
    pad[0] = buttons;
    pad[1] = 0u;
    state_library_input(m);
    io.size = (uint32_t)sizeof io;
    io.video = native;
    io.video_pitch = W;
    io.audio = expected_audio;
    io.audio_capacity = 962u;
    CHECK_EQ_U64(muhtari_run_frame(m, &io), MUHTARI_STATUS_OK);
    checking_audio = 1;
    expected_count = io.audio_count;
    audio_position = 0u;
    video_calls = batch_calls = 0;
    batch_frames = sample_frames = 0u;
    p_run();
    checking_audio = 0;
    CHECK_EQ_U64(video_calls, 1u);
    CHECK_EQ_U64(video_width, W);
    CHECK_EQ_U64(video_height, 242u);
    CHECK_EQ_U64(audio_position, io.audio_count);
    CHECK_EQ_U64(batch_calls, 1u);
    CHECK_EQ_U64(batch_frames, io.audio_count);
    compare_region_frame(native, 242u, MUHTARI_REGION_NTSC);
    info.size = (uint32_t)sizeof info;
    CHECK_EQ_U64(muhtari_get_info(m, &info), MUHTARI_STATUS_OK);
    CHECK_EQ_U64(info.width, W);
    CHECK_EQ_U64(info.height, 242u);
    CHECK_EQ_U64(p_serialize_size(), muhtari_state_size(m));
    if (reference_slot >= 0 && reference_slot < 2) {
        unsigned slot = (unsigned)reference_slot;
        if (capture) {
            memcpy(state_reference_native[slot], native, W * 242u);
            memcpy(state_reference_audio[slot], expected_audio,
                   io.audio_count * sizeof expected_audio[0]);
            state_reference_audio_count[slot] = io.audio_count;
        } else {
            CHECK(memcmp(state_reference_native[slot], native, W * 242u) == 0);
            CHECK_EQ_U64(state_reference_audio_count[slot], io.audio_count);
            CHECK(memcmp(state_reference_audio[slot], expected_audio,
                         io.audio_count * sizeof expected_audio[0]) == 0);
        }
    }
}

static void state_check_current(muhtari *m, const uint8_t *expected, size_t bytes)
{
    uint8_t *library = (uint8_t *)malloc(bytes);
    uint8_t *module_state = (uint8_t *)malloc(bytes);
    CHECK(library != NULL);
    CHECK(module_state != NULL);
    if (library != NULL && module_state != NULL) {
        CHECK_EQ_U64(muhtari_save_state(m, library, bytes), MUHTARI_STATUS_OK);
        CHECK(p_serialize(module_state, bytes));
        CHECK(memcmp(library, expected, bytes) == 0);
        CHECK(memcmp(module_state, expected, bytes) == 0);
    }
    free(library);
    free(module_state);
}

static void state_check_unavailable(const uint8_t *state, size_t bytes)
{
    uint8_t out[16];
    memset(out, 0xA5, sizeof out);
    CHECK_EQ_U64(p_serialize_size(), 0u);
    CHECK(!p_serialize(out, sizeof out));
    for (size_t i = 0u; i < sizeof out; i++)
        CHECK_EQ_U64(out[i], 0xA5u);
    CHECK(!p_unserialize(state, bytes));
}

static void case_state(void)
{
    static const uint8_t invalid[16] = {0};
    static const uint32_t replay_buttons[2] = {
        (1u << RETRO_DEVICE_ID_JOYPAD_UP) | (1u << RETRO_DEVICE_ID_JOYPAD_B),
        (1u << RETRO_DEVICE_ID_JOYPAD_RIGHT) | (1u << RETRO_DEVICE_ID_JOYPAD_A)};
    static const enum retro_savestate_context contexts[3] = {
        RETRO_SAVESTATE_CONTEXT_NORMAL, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE,
        RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY};
    struct retro_game_info game = {0}, bad = {0};
    muhtari_config cfg = {0};
    muhtari_media media = {0};
    muhtari_cart_info cart = {0};
    muhtari_battery_info battery_info = {0};
    muhtari *m = NULL;
    uint8_t *saved = NULL, *current = NULL, *extra = NULL, *again = NULL;
    uint8_t *saved_battery = NULL;
    uint8_t *module_battery = NULL;
    size_t bytes = 0u;

    savestate_context_available = false;
    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(batch);
    p_set_input_poll(on_poll);
    p_set_input_state(input);
    CHECK_EQ_U64(p_serialize_size(), 0u);
    bad.data = invalid;
    bad.size = sizeof invalid;
    CHECK_EQ_U64(p_load_game(&bad), 0u);
    CHECK_EQ_U64(p_serialize_size(), 0u);

    game.data = files[0];
    game.size = file_sizes[0];
    CHECK_EQ_U64(p_load_game(&game), 1u);
    cfg.size = (uint32_t)sizeof cfg;
    cfg.allocator.alloc = host_alloc;
    cfg.allocator.free = host_free;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    media.size = (uint32_t)sizeof media;
    media.image = files[0];
    media.image_size = file_sizes[0];
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    cart.size = (uint32_t)sizeof cart;
    CHECK_EQ_U64(muhtari_probe(files[0], file_sizes[0], &cart), MUHTARI_STATUS_OK);
    battery_info.size = (uint32_t)sizeof battery_info;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery_info), MUHTARI_STATUS_OK);
    for (unsigned p = 0u; p < 2u; p++) {
        state_device[p] = p == 0u ? cart.port1 : cart.port2;
        if (battery_info.eeprom_port == p + 1u)
            state_device[p] = battery_info.eeprom_device;
        if (state_device[p] == MUHTARI_PORT_NONE)
            state_device[p] = MUHTARI_PORT_UNPLUGGED;
    }
    pad[0] = 0u;
    pad[1] = 0u;
    state_library_input(m);
    module_battery = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    CHECK(module_battery != NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), battery_info.bytes);

    bytes = muhtari_state_size(m);
    CHECK(bytes > 0u && bytes <= TEST_STATE_MAX_BYTES);
    CHECK_EQ_U64(p_serialize_size(), bytes);
    if (bytes == 0u || bytes > TEST_STATE_MAX_BYTES || p_serialize_size() != bytes ||
        module_battery == NULL) {
        muhtari_destroy(m);
        stop();
        return;
    }
    saved = (uint8_t *)malloc(bytes);
    current = (uint8_t *)malloc(bytes);
    extra = (uint8_t *)malloc(bytes + 1u);
    again = (uint8_t *)malloc(bytes + 16u);
    saved_battery = (uint8_t *)malloc(battery_info.bytes);
    CHECK(saved != NULL && current != NULL && extra != NULL && again != NULL &&
          saved_battery != NULL);
    if (saved == NULL || current == NULL || extra == NULL || again == NULL ||
        saved_battery == NULL) {
        free(saved);
        free(current);
        free(extra);
        free(again);
        free(saved_battery);
        muhtari_destroy(m);
        stop();
        return;
    }
    CHECK_EQ_U64(muhtari_save_state(m, saved, bytes), MUHTARI_STATUS_OK);
    memcpy(saved_battery, battery_info.data, battery_info.bytes);
    memset(again, 0xA5, bytes + 16u);
    CHECK(p_serialize(again, bytes + 16u));
    CHECK(memcmp(again, saved, bytes) == 0);
    for (size_t i = bytes; i < bytes + 16u; i++)
        CHECK_EQ_U64(again[i], 0xA5u);
    CHECK_EQ_U64(muhtari_save_state(m, current, bytes), MUHTARI_STATUS_OK);
    CHECK(memcmp(saved, current, bytes) == 0);
    state_check_battery(m, module_battery);

    state_frame(m, (1u << RETRO_DEVICE_ID_JOYPAD_B) | (1u << RETRO_DEVICE_ID_JOYPAD_UP), -1, false);
    CHECK_EQ_U64(muhtari_save_state(m, saved, bytes), MUHTARI_STATUS_OK);
    memcpy(saved_battery, battery_info.data, battery_info.bytes);
    memset(again, 0xA5, bytes + 16u);
    CHECK(p_serialize(again, bytes + 16u));
    CHECK(memcmp(again, saved, bytes) == 0);
    for (size_t i = bytes; i < bytes + 16u; i++)
        CHECK_EQ_U64(again[i], 0xA5u);

    for (unsigned i = 0u; i < 2u; i++)
        state_frame(m, replay_buttons[i], (int)i, true);
    CHECK_EQ_U64(muhtari_save_state(m, current, bytes), MUHTARI_STATUS_OK);
    CHECK(p_serialize(again, bytes));
    CHECK(memcmp(current, again, bytes) == 0);

    savestate_context_available = true;
    for (unsigned c = 0u; c < 4u; c++) {
        if (c < 3u) {
            savestate_context = contexts[c];
        } else {
            savestate_context_available = false;
        }
        CHECK_EQ_U64(p_serialize_size(), bytes);
        CHECK(!p_unserialize(NULL, bytes));
        CHECK(!p_unserialize(saved, bytes - 1u));
        memcpy(extra, saved, bytes);
        extra[bytes] = 0x5Au;
        CHECK(!p_unserialize(extra, bytes + 1u));
        state_check_current(m, current, bytes);
        memset(again, 0xA5, bytes + 16u);
        CHECK(p_serialize(again, bytes + 16u));
        CHECK(memcmp(again, current, bytes) == 0);
        for (size_t i = bytes; i < bytes + 16u; i++)
            CHECK_EQ_U64(again[i], 0xA5u);
    }

    uint8_t *live_module_bytes = (uint8_t *)p_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    muhtari_battery_info before_restore = {0};
    before_restore.size = (uint32_t)sizeof before_restore;
    CHECK_EQ_U64(muhtari_get_battery(m, &before_restore), MUHTARI_STATUS_OK);
    CHECK(live_module_bytes == module_battery);
    CHECK(before_restore.data != NULL && before_restore.bytes != 0u);
    if (before_restore.data != NULL && before_restore.bytes != 0u) {
        uint8_t changed = saved_battery[0] ^ 1u;
        before_restore.data[0] = changed;
        live_module_bytes[0] = changed;
    }
    uint64_t generation_before_restore = before_restore.generation;
    for (unsigned c = 0u; c < 4u; c++) {
        if (c < 3u) {
            savestate_context_available = true;
            savestate_context = contexts[c];
        } else {
            savestate_context_available = false;
        }
        CHECK(p_unserialize(saved, bytes));
        CHECK_EQ_U64(muhtari_load_state(m, saved, bytes), MUHTARI_STATUS_OK);
        CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == module_battery);
        state_check_battery(m, module_battery);
        muhtari_battery_info after_restore = {0};
        after_restore.size = (uint32_t)sizeof after_restore;
        CHECK_EQ_U64(muhtari_get_battery(m, &after_restore), MUHTARI_STATUS_OK);
        CHECK_EQ_U64(after_restore.generation, generation_before_restore + 1u);
        state_check_current(m, saved, bytes);
    }

    savestate_context_available = true;
    savestate_context = RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY;
    CHECK_EQ_U64(p_serialize_size(), 0u);
    memset(again, 0x5A, bytes + 16u);
    CHECK(!p_serialize(again, bytes + 16u));
    for (size_t i = 0u; i < bytes + 16u; i++)
        CHECK_EQ_U64(again[i], 0x5Au);
    CHECK(!p_unserialize(saved, bytes));
    savestate_context_available = false;
    state_check_current(m, saved, bytes);

    for (unsigned i = 0u; i < 2u; i++)
        state_frame(m, replay_buttons[i], (int)i, false);
    CHECK_EQ_U64(muhtari_save_state(m, current, bytes), MUHTARI_STATUS_OK);
    CHECK(p_serialize(again, bytes));
    CHECK(memcmp(current, again, bytes) == 0);
    state_check_battery(m, module_battery);

    p_unload_game();
    state_check_unavailable(saved, bytes);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_load_game(&bad), 0u);
    state_check_unavailable(saved, bytes);

    CHECK_EQ_U64(p_load_game(NULL), 1u);
    CHECK_EQ_U64(p_serialize_size(), 0u);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    muhtari *card = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &card), MUHTARI_STATUS_OK);
    if (card != NULL) {
        CHECK_EQ_U64(muhtari_state_size(card), 0u);
        muhtari_destroy(card);
    }
    CHECK_EQ_U64(p_load_game(&bad), 0u);
    state_check_unavailable(saved, bytes);

    struct retro_game_info replacement = {0};
    replacement.data = files[1];
    replacement.size = file_sizes[1];
    CHECK_EQ_U64(p_load_game(&replacement), 1u);
    CHECK(p_serialize_size() > 0u);
    CHECK(p_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
    CHECK_EQ_U64(p_get_memory_size(RETRO_MEMORY_SAVE_RAM), 0u);
    muhtari_destroy(m);
    m = NULL;
    CHECK_EQ_U64(muhtari_create(&cfg, &m), MUHTARI_STATUS_OK);
    media.image = files[1];
    media.image_size = file_sizes[1];
    CHECK_EQ_U64(muhtari_load(m, &media), MUHTARI_STATUS_OK);
    cart.size = (uint32_t)sizeof cart;
    CHECK_EQ_U64(muhtari_probe(files[1], file_sizes[1], &cart), MUHTARI_STATUS_OK);
    battery_info.size = (uint32_t)sizeof battery_info;
    CHECK_EQ_U64(muhtari_get_battery(m, &battery_info), MUHTARI_STATUS_OK);
    for (unsigned p = 0u; p < 2u; p++) {
        state_device[p] = p == 0u ? cart.port1 : cart.port2;
        if (battery_info.eeprom_port == p + 1u)
            state_device[p] = battery_info.eeprom_device;
        if (state_device[p] == MUHTARI_PORT_NONE)
            state_device[p] = MUHTARI_PORT_UNPLUGGED;
    }
    pad[0] = 0u;
    pad[1] = 0u;
    state_library_input(m);
    size_t replacement_bytes = muhtari_state_size(m);
    uint8_t *replacement_state = (uint8_t *)malloc(replacement_bytes);
    uint8_t *module_state = (uint8_t *)malloc(replacement_bytes);
    CHECK(replacement_bytes > 0u);
    CHECK(replacement_state != NULL && module_state != NULL);
    if (replacement_bytes > 0u && replacement_state != NULL && module_state != NULL) {
        CHECK_EQ_U64(muhtari_save_state(m, replacement_state, replacement_bytes),
                     MUHTARI_STATUS_OK);
        CHECK(p_serialize(module_state, replacement_bytes));
        if (memcmp(replacement_state, module_state, replacement_bytes) != 0) {
            for (size_t i = 0u; i < replacement_bytes; i++) {
                if (i >= 24u && i < 28u)
                    continue;
                if (replacement_state[i] != module_state[i]) {
                    fprintf(stderr,
                            "replacement state differs at byte %zu: library %02x module %02x\n", i,
                            (unsigned)replacement_state[i], (unsigned)module_state[i]);
                    break;
                }
            }
        }
        CHECK(memcmp(replacement_state, module_state, replacement_bytes) == 0);
    }
    free(replacement_state);
    free(module_state);
    CHECK_EQ_U64(p_load_game(&bad), 0u);
    state_check_unavailable(saved, bytes);
    p_unload_game();
    state_check_unavailable(saved, bytes);
    stop();
    CHECK_EQ_U64(p_serialize_size(), 0u);
    muhtari_destroy(m);
    free(saved);
    free(current);
    free(extra);
    free(again);
    free(saved_battery);
    savestate_context_available = false;
    savestate_context = RETRO_SAVESTATE_CONTEXT_NORMAL;
}

/* ---- rewind ---- */

#define REWIND_FRAMES 600u

/* What the straight run showed: each frame's picture and sound, and the state
   before the first frame and after each one. */
static struct {
    uint64_t video[REWIND_FRAMES];
    uint64_t audio[REWIND_FRAMES];
    uint8_t *states; /* REWIND_FRAMES + 1 entries of bytes each */
    size_t bytes;
    int nonzero; /* samples that were not silence */
} history;
static uint8_t rewind_scratch[TEST_STATE_MAX_BYTES];

static uint8_t *history_state(unsigned i)
{
    return history.states + (size_t)i * history.bytes;
}

/* Runs frame i with its input: released, Right held for frames 120 to 359,
   released. */
static void rewind_run(unsigned i)
{
    pad[0] = i >= 120u && i < 360u ? BIT(RIGHT) : 0u;
    video_calls = video_null = batch_calls = 0;
    batch_hash = FNV_BASIS;
    p_run();
    CHECK_EQ_U64(video_calls, 1u);
    CHECK_EQ_U64(video_null, 0u);
    CHECK_EQ_U64(batch_calls, 1u);
}

/* Whether frame i, just run, gave the straight run's picture, sound and
   state. */
static bool rewind_matches(unsigned i)
{
    return frame_hash() == history.video[i] && batch_hash == history.audio[i] &&
           p_serialize(rewind_scratch, history.bytes) &&
           memcmp(rewind_scratch, history_state(i + 1u), history.bytes) == 0;
}

/* Replays the history from its last frame to its first, each frame from the
   state `skew` entries after its own. Returns the first frame that differs, or
   REWIND_FRAMES when none does. */
static unsigned rewind_walk(unsigned skew)
{
    unsigned i;
    for (i = REWIND_FRAMES; i-- > 0u;) {
        CHECK(p_unserialize(history_state(i + skew), history.bytes));
        rewind_run(i);
        if (!rewind_matches(i)) {
            return i;
        }
    }
    return REWIND_FRAMES;
}

/* Records files[slot], then replays it: saving and loading before every
   frame, and backwards as a frontend's rewind does. */
static void rewind_cart(int slot)
{
    unsigned i, differ = 0u;

    start(slot);
    history.bytes = p_serialize_size();
    CHECK(history.bytes > 0u && history.bytes <= TEST_STATE_MAX_BYTES);
    if (history.bytes == 0u || history.bytes > TEST_STATE_MAX_BYTES) {
        stop();
        return;
    }
    history.states = (uint8_t *)malloc(history.bytes * (REWIND_FRAMES + 1u));
    CHECK(history.states != NULL);
    if (history.states == NULL) {
        stop();
        return;
    }
    batch_nonzero = 0;
    CHECK(p_serialize(history_state(0u), history.bytes));
    for (i = 0u; i < REWIND_FRAMES; i++) {
        rewind_run(i);
        history.video[i] = frame_hash();
        history.audio[i] = batch_hash;
        CHECK(p_serialize(history_state(i + 1u), history.bytes));
    }
    history.nonzero = batch_nonzero;
    stop();

    start(slot);
    for (i = 0u; i < REWIND_FRAMES; i++) {
        CHECK(p_serialize(rewind_scratch, history.bytes));
        CHECK(p_unserialize(rewind_scratch, history.bytes));
        rewind_run(i);
        differ += !rewind_matches(i);
    }
    CHECK_EQ_U64(differ, 0u);
    CHECK_EQ_U64(rewind_walk(0u), REWIND_FRAMES);
    /* Control: the neighbouring state must not pass for the right one. */
    CHECK(rewind_walk(1u) < REWIND_FRAMES);
    stop();
    free(history.states);
    history.states = NULL;
}

/* files[0] changes its picture under input, files[1] plays sound that changes
   between frames; without both, the comparisons would hold for a core that
   showed or played the same thing throughout. */
static void case_state_rewind(void)
{
    unsigned i, changed = 0u;

    rewind_cart(0);
    CHECK(history.video[119] != history.video[REWIND_FRAMES - 1u]);
    rewind_cart(1);
    CHECK(history.nonzero > 0);
    for (i = 1u; i < REWIND_FRAMES; i++) {
        changed += history.audio[i] != history.audio[i - 1u];
    }
    CHECK(changed > 0u);
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*run)(void);
        int files;
    } cases[] = {
        {"ym", case_ym, 1},
        {"pair", case_pair, 1},
        {"audio", case_audio, 1},
        {"input", case_input, 1},
        {"layout", case_layout, 1},
        {"devices", case_devices, 1},
        {"reset", case_reset, 1},
        {"options", case_options, 1},
        {"memory_map", case_memory_map, 3},
        {"practice_reset", case_practice_reset, 2},
        {"souper_trace", case_souper_trace, 1},
        {"battery", case_battery, 0},
        {"battery_order", case_battery_order, 0},
        {"state", case_state, 2},
        {"state_rewind", case_state_rewind, 2},
    };
    size_t i;
    int found = 0;

    if (argc < 3) {
        fprintf(stderr,
                "usage: muhtari-test-libretro-host <module> xrgb8888|rgb565|<case> <file>...\n");
        return 2;
    }
    if (!module_open(argv[1])) {
        fprintf(stderr, "cannot load %s\n", argv[1]);
        return 1;
    }
    resolve_all();
    CHECK_EQ_U64(missing, 0);
    if (missing != 0) {
        module_close();
        CHECK_DONE();
    }
    if (argc == 3 && (strcmp(argv[2], "xrgb8888") == 0 || strcmp(argv[2], "rgb565") == 0)) {
        rgb565 = strcmp(argv[2], "rgb565") == 0;
        card();
        found = 1;
    }
    if (argc == 4 && strcmp(argv[2], "hsc_firmware") == 0) {
        found = 1;
        case_hsc_firmware(argv[3]);
    }
    /* bios <cart> <bios file> <system directory> */
    if (argc == 6 && strcmp(argv[2], "bios") == 0) {
        found = 1;
        if (!read_file(argv[3], 0) || !read_file(argv[4], 1)) {
            return 1;
        }
        case_bios(argv[5]);
    }
    for (i = 0; !found && i < sizeof cases / sizeof cases[0]; i++) {
        if (strcmp(argv[2], cases[i].name) == 0) {
            int f;
            found = 1;
            if (argc != 3 + cases[i].files) {
                fprintf(stderr, "%s needs %d file(s)\n", cases[i].name, cases[i].files);
                return 2;
            }
            for (f = 0; f < cases[i].files; f++) {
                if (!read_file(argv[3 + f], f)) {
                    return 1;
                }
            }
            cases[i].run();
        }
    }
    if (!found) {
        fprintf(stderr, "unknown case %s\n", argv[2]);
        module_close();
        return 2;
    }
    free(files[0]);
    free(files[1]);
    free(files[2]);
    module_close();
    CHECK_DONE();
}
