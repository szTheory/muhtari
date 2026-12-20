/* The runner's sweep: judge images on the shared ladder and print the rungs
   each reached and the first reason it stopped (docs/local-sweep.md). The
   whole command line is --sweep PATH [--share]. Runner-only; not installed. */
#ifndef MUHTARI_RUNNER_SWEEP_H
#define MUHTARI_RUNNER_SWEEP_H

#include <stddef.h>
#include <stdio.h>

#ifdef MUHTARI__SWEEP_MEM_CONTROL
/* The sweep allocator's live and peak byte counts, for the memory control. */
extern size_t muhtari__sweep_peak_bytes;
extern size_t muhtari__sweep_live_bytes;
#endif

/* Judges PATH, a file or a directory, and writes the per-image lines and the
   summary to out. Returns the runner exit status: a failure is 1, a refusal
   77, a pass 0. share suppresses the per-image lines. */
int muhtari__sweep_run(const char *path, int share, FILE *out);

#endif /* MUHTARI_RUNNER_SWEEP_H */
