/* The sweep ladder: one fixed input script, five rungs and their stops,
   shared by the compatibility-ledger predicate and the runner
   (docs/local-sweep.md). Runner-only code; not installed. */
#ifndef MUHTARI_RUNNER_LADDER_H
#define MUHTARI_RUNNER_LADDER_H

#include <stddef.h>
#include <stdint.h>

#include "muhtari.h"

/* The ladder's length, and the first frame on which its script presses
   anything. Pause is not scripted: it freezes a title, so every later input
   would read as no response. */
#ifndef MUHTARI__LADDER_FRAMES
#define MUHTARI__LADDER_FRAMES 600u
#endif
#ifndef MUHTARI__LADDER_FIRST_INPUT
#define MUHTARI__LADDER_FIRST_INPUT 121u
#endif

/* One step of the fixed script: from first through last inclusive, port 1's
   buttons and the console switches. */
struct muhtari__ladder_step {
    uint32_t first, last, buttons, switches;
};

/* The script, in frame order, and its step count. */
extern const struct muhtari__ladder_step muhtari__ladder_script[];
extern const size_t muhtari__ladder_script_count;

/* The rungs, in the order docs/local-sweep.md lists them. */
enum muhtari__ladder_rung {
    MUHTARI__LADDER_RUNG_LOADS,
    MUHTARI__LADDER_RUNG_DRAWS,
    MUHTARI__LADDER_RUNG_CHANGES,
    MUHTARI__LADDER_RUNG_SOUND,
    MUHTARI__LADDER_RUNG_RESPONDS,
    MUHTARI__LADDER_RUNG_COUNT
};

/* How a climb ended. INPUT_ERROR is reserved for a caller that sets its own
   input and reports a refused press; the predicate's driver prints nothing
   for it. */
enum muhtari__ladder_stop {
    MUHTARI__LADDER_STOP_DONE,
    MUHTARI__LADDER_STOP_FRAME_ERROR,
    MUHTARI__LADDER_STOP_INPUT_ERROR
};

/* The names the ladder prints. The first rung, the done stop and the
   invalid-image refusal are macros so a control can redefine one and prove
   both consumers share it. */
#ifndef MUHTARI__LADDER_RUNG_LOADS_NAME
#define MUHTARI__LADDER_RUNG_LOADS_NAME "loads"
#endif
#ifndef MUHTARI__LADDER_STOP_DONE_NAME
#define MUHTARI__LADDER_STOP_DONE_NAME "done"
#endif
#ifndef MUHTARI__LADDER_REFUSAL_INVALID_IMAGE_NAME
#define MUHTARI__LADDER_REFUSAL_INVALID_IMAGE_NAME "invalid-image"
#endif

/* The rung's name, as the sweep prints it. */
const char *muhtari__ladder_rung_name(enum muhtari__ladder_rung rung);

/* The stop's name: "done", "frame-error" or "input-error". */
const char *muhtari__ladder_stop_name(enum muhtari__ladder_stop stop);

/* The code for a refusal of the image itself, or NULL for a fault of the
   arguments, the BIOS or the instance. */
const char *muhtari__ladder_refusal_name(muhtari_status st);

/* The number of refusal statuses the ladder names. ladder.c asserts its
   refusal table has exactly this many entries, and a consumer sizes its own
   per-refusal tallies from it, so a refusal added to the table keeps the
   summary in step. */
#define MUHTARI__LADDER_REFUSAL_COUNT 7u

/* The index of st in the ladder's refusal table, in the order the summary
   counts them, or -1 when the ladder does not name st as a refusal. */
int muhtari__ladder_refusal_index(muhtari_status st);

/* The refusal name at index, in the ladder's counting order; index is below
   MUHTARI__LADDER_REFUSAL_COUNT. */
const char *muhtari__ladder_refusal_name_at(size_t index);

/* One side of the ladder: an instance, the buffers it renders into and the
   audio buffer's capacity. samples is the last frame's audio count. */
struct muhtari__ladder_side {
    muhtari *m;
    uint8_t *video;
    int16_t *audio;
    uint32_t audio_capacity;
    uint32_t samples;
};

/* Called once for each rung, as it is first reached. */
typedef void (*muhtari__ladder_on_rung)(void *user, enum muhtari__ladder_rung rung);

/* Runs both sides in lockstep for MUHTARI__LADDER_FRAMES frames, side 0
   scripted and side 1 released, keeping frame 1 of side 0 in first, which
   holds frame_bytes bytes. Every buffer is caller-owned and at least a PAL
   frame wide. Returns the stop; on FRAME_ERROR, *frame and *status get the
   failing frame, counted from 1, and the core's status. Calls on_rung once
   per newly reached rung, so a caller keeps its own flush and partial
   output. Allocates nothing and does no I/O. */
enum muhtari__ladder_stop muhtari__ladder_climb(struct muhtari__ladder_side side[2], uint8_t *first,
                                                size_t frame_bytes, muhtari__ladder_on_rung on_rung,
                                                void *user, uint64_t *frame,
                                                muhtari_status *status);

#endif /* MUHTARI_RUNNER_LADDER_H */
