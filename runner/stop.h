/* Runner-only platform requests; the core never sees a signal or callback. */
#ifndef MUHTARI_RUNNER_STOP_H
#define MUHTARI_RUNNER_STOP_H

/* Make closed pipes report write failures before any command can print. */
void muhtari__ignore_sigpipe(void);

/* Install stop and save handlers after the command line is valid. */
void muhtari__stop_install(void);

/* 1 once SIGINT or SIGTERM has arrived, else 0. */
int muhtari__stop_requested(void);

/* Consume a coalesced on-demand save request before starting file I/O. */
int muhtari__flush_requested(void);

#endif /* MUHTARI_RUNNER_STOP_H */
