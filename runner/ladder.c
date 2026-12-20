/* The sweep ladder (docs/local-sweep.md): the fixed script, the rungs, the
   stops and the climb, shared by the compatibility-ledger predicate and the
   runner. */
#include "ladder.h"

#include <string.h>

#include "internal.h"

const struct muhtari__ladder_step muhtari__ladder_script[] = {
    {MUHTARI__LADDER_FIRST_INPUT, 130u, 0u, MUHTARI_SWITCH_SELECT},
    {181u, 190u, 0u, MUHTARI_SWITCH_RESET},
    {241u, 250u, MUHTARI_BUTTON_1, 0u},
    {301u, 310u, MUHTARI_BUTTON_2, 0u},
    {361u, 420u, MUHTARI_BUTTON_RIGHT, 0u},
    {421u, 480u, MUHTARI_BUTTON_LEFT, 0u},
    {481u, 540u, MUHTARI_BUTTON_UP, 0u},
    {541u, MUHTARI__LADDER_FRAMES, MUHTARI_BUTTON_DOWN, 0u},
};
const size_t muhtari__ladder_script_count =
    sizeof muhtari__ladder_script / sizeof muhtari__ladder_script[0];

const char *muhtari__ladder_rung_name(enum muhtari__ladder_rung rung)
{
    static const char *const names[MUHTARI__LADDER_RUNG_COUNT] = {
        MUHTARI__LADDER_RUNG_LOADS_NAME, "draws", "changes", "sound", "responds"};
    return names[rung];
}

const char *muhtari__ladder_stop_name(enum muhtari__ladder_stop stop)
{
    switch (stop) {
    case MUHTARI__LADDER_STOP_DONE:
        return MUHTARI__LADDER_STOP_DONE_NAME;
    case MUHTARI__LADDER_STOP_FRAME_ERROR:
        return "frame-error";
    case MUHTARI__LADDER_STOP_INPUT_ERROR:
        return "input-error";
    }
    return "";
}

/* The refusal statuses the ladder names, in the order the sweep summary
   counts them. This table is the single source for the names and their order;
   a refusal added to the ladder is added here, and MUHTARI__LADDER_REFUSAL_COUNT
   (asserted below) keeps every consumer's tally sized to match. */
struct muhtari__ladder_refusal_entry {
    muhtari_status status;
    const char *name;
};

static const struct muhtari__ladder_refusal_entry muhtari__ladder_refusals[] = {
    {MUHTARI_STATUS_ERR_INVALID_IMAGE, MUHTARI__LADDER_REFUSAL_INVALID_IMAGE_NAME},
    {MUHTARI_STATUS_ERR_TRUNCATED_IMAGE, "truncated-image"},
    {MUHTARI_STATUS_ERR_UNSUPPORTED_SIZE, "unsupported-size"},
    {MUHTARI_STATUS_ERR_UNSUPPORTED_2600, "unsupported-2600"},
    {MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD, "unsupported-board"},
    {MUHTARI_STATUS_ERR_UNSUPPORTED_REGION, "unsupported-region"},
    {MUHTARI_STATUS_ERR_UNSUPPORTED_DEVICE, "unsupported-device"},
};

_Static_assert(sizeof muhtari__ladder_refusals / sizeof muhtari__ladder_refusals[0] ==
                   (size_t)MUHTARI__LADDER_REFUSAL_COUNT,
               "MUHTARI__LADDER_REFUSAL_COUNT must match the refusal table");

int muhtari__ladder_refusal_index(muhtari_status st)
{
    for (size_t i = 0; i < (size_t)MUHTARI__LADDER_REFUSAL_COUNT; i++) {
        if (muhtari__ladder_refusals[i].status == st)
            return (int)i;
    }
    return -1;
}

const char *muhtari__ladder_refusal_name_at(size_t index)
{
    return muhtari__ladder_refusals[index].name;
}

const char *muhtari__ladder_refusal_name(muhtari_status st)
{
    int index = muhtari__ladder_refusal_index(st);
    return index < 0 ? NULL : muhtari__ladder_refusals[index].name;
}

/* Runs one frame into the side's buffers, keeping the audio sample count;
   returns the frame's status. */
static muhtari_status frame_into(struct muhtari__ladder_side *side)
{
    muhtari_frame io;
    memset(&io, 0, sizeof io);
    io.size = (uint32_t)sizeof io;
    io.video = side->video;
    io.video_pitch = MUHTARI__WIDTH;
    io.audio = side->audio;
    io.audio_capacity = side->audio_capacity;
    muhtari_status st = muhtari_run_frame(side->m, &io);
    side->samples = io.audio_count;
    return st;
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

/* Sets port 1 and the switches as the script holds them on frame f, or all
   released when scripted is 0. */
static muhtari_status ladder_input(muhtari *m, uint32_t f, int scripted)
{
    muhtari_input in;
    memset(&in, 0, sizeof in);
    in.size = (uint32_t)sizeof in;
    for (size_t i = 0u; scripted && i < muhtari__ladder_script_count; i++) {
        if (f >= muhtari__ladder_script[i].first && f <= muhtari__ladder_script[i].last) {
            in.buttons[0] = muhtari__ladder_script[i].buttons;
            in.switches = muhtari__ladder_script[i].switches;
        }
    }
    return muhtari_set_input(m, &in);
}

/* Reports a rung the first time it is reached. */
static void reach(int *reached, enum muhtari__ladder_rung rung, muhtari__ladder_on_rung on_rung,
                  void *user)
{
    if (!reached[rung]) {
        reached[rung] = 1;
        on_rung(user, rung);
    }
}

enum muhtari__ladder_stop muhtari__ladder_climb(struct muhtari__ladder_side side[2], uint8_t *first,
                                                size_t frame_bytes, muhtari__ladder_on_rung on_rung,
                                                void *user, uint64_t *frame, muhtari_status *status)
{
    int reached[MUHTARI__LADDER_RUNG_COUNT] = {0};
    int heard = 0;
    int16_t first_sample = 0;
    *frame = 0u;
    *status = MUHTARI_STATUS_OK;
    for (uint32_t f = 1u; f <= MUHTARI__LADDER_FRAMES; f++) {
        for (int i = 0; i < 2; i++) {
            if (ladder_input(side[i].m, f, i == 0) != MUHTARI_STATUS_OK) {
                return MUHTARI__LADDER_STOP_INPUT_ERROR;
            }
            muhtari_status st = frame_into(&side[i]);
            if (st != MUHTARI_STATUS_OK) {
                *frame = side[i].m->frames + 1u;
                *status = st;
                return MUHTARI__LADDER_STOP_FRAME_ERROR;
            }
        }
        reach(reached, MUHTARI__LADDER_RUNG_LOADS, on_rung, user);
        const uint8_t *v = side[0].video;
        if (frame_nonuniform(v, frame_bytes)) {
            reach(reached, MUHTARI__LADDER_RUNG_DRAWS, on_rung, user);
        }
        if (f == 1u) {
            memcpy(first, v, frame_bytes);
        } else if (memcmp(first, v, frame_bytes) != 0) {
            reach(reached, MUHTARI__LADDER_RUNG_CHANGES, on_rung, user);
        }
        for (uint32_t i = 0u; i < side[0].samples; i++) {
            if (!heard) {
                heard = 1;
                first_sample = side[0].audio[i];
            } else if (side[0].audio[i] != first_sample) {
                reach(reached, MUHTARI__LADDER_RUNG_SOUND, on_rung, user);
                break;
            }
        }
        if (f >= MUHTARI__LADDER_FIRST_INPUT &&
            (side[0].samples != side[1].samples || memcmp(v, side[1].video, frame_bytes) != 0 ||
             memcmp(side[0].audio, side[1].audio, side[0].samples * sizeof *side[0].audio) != 0)) {
            reach(reached, MUHTARI__LADDER_RUNG_RESPONDS, on_rung, user);
        }
    }
    return MUHTARI__LADDER_STOP_DONE;
}
