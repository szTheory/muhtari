/* The runner's sweep: judge images on the shared ladder and print the rungs
   each reached and the first reason it stopped (docs/local-sweep.md). The
   whole command line is --sweep PATH [--share]. Runner-only; not installed. */
#ifndef MUHTARI_RUNNER_SWEEP_H
#define MUHTARI_RUNNER_SWEEP_H

#include <stddef.h>
#include <stdio.h>

/* The sorted name list's caps: entries and the bytes their names take. A run
   that would cross either prints a path-free error and the summary so far. */
#define MUHTARI__SWEEP_MAX_ENTRIES 65536u
#define MUHTARI__SWEEP_MAX_NAME_BYTES (16u * 1024u * 1024u)

/* One run's walk output: the relative paths, joined with '/', and the bytes
   they take. Sorted by the path bytes before any image is judged. */
struct muhtari__sweep_entries {
    char **items;
    size_t count;
    size_t capacity;
    size_t name_bytes;
};

/* Starts an empty list and frees every name it holds. */
void muhtari__sweep_entries_init(struct muhtari__sweep_entries *entries);
void muhtari__sweep_entries_free(struct muhtari__sweep_entries *entries);

/* Appends one relative path. Returns 0, or -1 when the entry count or the
   name-byte cap would be crossed; nothing is appended on -1. */
int muhtari__sweep_entry_append(struct muhtari__sweep_entries *entries, const char *name);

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
