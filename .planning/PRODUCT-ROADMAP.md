---
title: "Product roadmap (rolling)"
summary: "Completed / Immediate / Next / Mid / Long direction for muhtari with evidence and promotion triggers."
read_when: "At every new-milestone and complete-milestone step, and when a finding changes priorities."
updated: 2026-12-16
---

# Product roadmap (rolling)

`ROADMAP.md` is the execution contract. This file carries direction beyond it;
seeds hold the supporting narratives. Planning milestones are separate from
package versions, which continue to follow the existing release workflow.

At every milestone boundary, reconcile shipped and partial work, keep unresolved
debt visible, re-rank the horizons, record why the order changed, promote only
scoped work, and snapshot this file at close.

## Completed — publish the merged Souper support (v9.0)

v9.0 shipped the already-merged Souper mapper as stable package v0.16.0 from
exact source `a0319a9c29886d776e37b818d38d36fe810f486d`. Exact-source CI
[43801428495](https://github.com/szTheory/muhtari/actions/runs/43801428495) and
Release [43801428444](https://github.com/szTheory/muhtari/actions/runs/43801428444)
passed, including publication and latest-install gates. The failed v0.15.0 tag
and draft stayed unchanged. README/status updates merged in PR #73 and phase
closeout in PR #74; their earlier main CI [43841380444](https://github.com/szTheory/muhtari/actions/runs/43841380444)
and Release [43841380334](https://github.com/szTheory/muhtari/actions/runs/43841380334)
receipts remain historical. Archive PR #75 merged source
`bac988bea6a4ec070943c11b83298ac1eee5a8c3`, with passing CI
[43854355858](https://github.com/szTheory/muhtari/actions/runs/43854355858) and
Release [43854356086](https://github.com/szTheory/muhtari/actions/runs/43854356086).
Post-archive state PR #76 established current source
`89b6ff82812cd5be873e9f90d32ac55fded8694b`, with passing current-main CI
[43866551295](https://github.com/szTheory/muhtari/actions/runs/43866551295) and
Release [43866551368](https://github.com/szTheory/muhtari/actions/runs/43866551368);
the latter skipped package work because no new release was created. This
publishes existing behavior; it adds no hardware claim or emulator feature. The
[Phase 26 tune-up report](milestones/v10.0-phases/26-measured-milestone-tune-up/26-TUNEUP.md)
records current timings, the report-only Nightly cancellation and the bounded
no-change decision.
See the [v9.0 audit](milestones/v9.0-MILESTONE-AUDIT.md)
and [Phase 25 release receipt](milestones/v9.0-phases/25-publish-the-corrected-souper-mapper/25-RELEASE.md).

The release version follows the settled pre-1.0 rule: feature releases bump the
minor version (DEC.14 in preparation/DECISIONS.md). The v0.13.1 recovery was an
explicitly one-time, owner-approved CI-only patch exception, not standing policy.
See the [v0.13.1 ship receipt](milestones/v5.0-SHIP.md#final-publication-and-current-main-closure--reconciled-2026-11-11).

## Completed — ship the YM2151 milestone

v6.0 is implemented, verified, archived and shipped: one source-qualified XM/YM2151
profile, integer deterministic mono sound, complete state/lifecycle, actual native
and portable deliverables/packages, genuine old/current legacy compatibility and
measured bounded cost. [Audit](milestones/v6.0-MILESTONE-AUDIT.md) and
[requirements](milestones/v6.0-REQUIREMENTS.md) retain the accepted scope and limits.
The source-qualified map/clock/version policy is settled; no blanket approval or
owner UAT is pending for local implementation.

v6.0 shipped as [v0.14.0](https://github.com/szTheory/muhtari/releases/tag/v0.14.0).
The [release run](https://github.com/szTheory/muhtari/actions/runs/43441765548),
including latest installation, passed. PR [#61](https://github.com/szTheory/muhtari/pull/61)
merged and current-main CI passed. See the [ship receipt](milestones/v6.0-SHIP.md).

No retail compatibility, physical XM clock/gain/audibility, browser/player,
handheld or unavailable-platform acceptance is inferred. Muhtari retains exactly
three deliverables and no device/UI code. No new numerical quota, dependency,
cache, workflow topology or unrelated deadline was introduced.

## Completed — v8.0 GameDrive contract qualification

v8.0 is archived and merged through PR
[#69](https://github.com/szTheory/muhtari/pull/69), with all five requirements
covered by the passing audit and both phase reports retaining passing verdicts.
The audit has no open items. Main CI passed on the merge commit in
[run 43765372722](https://github.com/szTheory/muhtari/actions/runs/43765372722);
Release passed and skipped package publication in
[run 43765372812](https://github.com/szTheory/muhtari/actions/runs/43765372812).
Neither run canceled jobs. No package tag was moved; v0.15.0 remains
unpublished. Its `override_closeout` accepts
the stale Phase 23 verification fingerprint after the merged timeout follow-up,
under GSD-HANDOFF §3, because the milestone audit covers the phase and exact-main
CI passes. Phase 24's implementation-readiness result is
**NO-GO**: firmware 26.01.2266 mentions a potential playback-glitch fix and
ADPCM save/load, but public sources still do not define a complete stream
timing/framing profile, independent exact-profile PCM oracle or finite resource
facts. The linked sample and encoder remain unlicensed and were not used.
No product implementation, sidecar, API/ABI, state-format or hardware change
was made. See the archived
[qualification](milestones/v8.0-phases/24-qualify-the-gamedrive-audio-contract/24-QUALIFICATION.md)
for the source ledger, confidence, contradictions, exclusions and reopen triggers.

Phase 23 recorded CI, release, hygiene and quality evidence. A later exact-source
timeout at `title.pal.bios` had one downstream quality artifact failure; six
successful main runs supplied 12 complete macOS x64 suite samples, with a
5.88-second maximum. PR #68 raised only that lane's registered timeout to
12 seconds, preserving its predicate and all other checks. PRs
[#67](https://github.com/szTheory/muhtari/pull/67) and
[#68](https://github.com/szTheory/muhtari/pull/68) are merged. Exact-main CI
passed at [run 43757444707](https://github.com/szTheory/muhtari/actions/runs/43757444707).
The Release workflow passed at
[run 43757444676](https://github.com/szTheory/muhtari/actions/runs/43757444676)
and skipped package publication. No v8 tag or package version was created.
The v0.15.0 tag/draft still targets the earlier source that failed its exact
Wasm32 gate; it remains unpublished and was not retargeted. The original
Phase 12/14 host and remote stops are unchanged.

### Completed — v10.0 headless developer trace

v10.0 shipped as stable v0.17.0 from exact source
333380b118f62b618cb6df29cdfdd4388efc7b22. PR #80 merged the archive. Its PR CI [44229018798](https://github.com/szTheory/muhtari/actions/runs/44229018798), post-merge main CI [44233889699](https://github.com/szTheory/muhtari/actions/runs/44233889699), and Release [44233889579](https://github.com/szTheory/muhtari/actions/runs/44233889579) passed. No new release PR was needed because the package version did not change.
The trace is bounded, runner-only, and preserves the public API, ABI and state
formats. Its audit has no blocking gaps. It records two deferred follow-ups:
the Windows extended-path false-positive and the Phase 27 deferred-register
count mismatch. The path guard fails closed and no overwrite case was found.
See the [v10.0 audit](milestones/v10.0-MILESTONE-AUDIT.md),
[archive](milestones/v10.0-ROADMAP.md) and the
[owner's closeout receipts](https://github.com/szTheory/muhtari/pull/80).

### Completed — v11.0 Windows extended-path support

v11.0 completed the measured delivery/maintenance tune-up, reconciled the
Phase 27 deferred-register counts without changing verdicts, and shipped
explicit absolute Windows drive and extended UNC path support throughout
`muhtari-run`. Actual Windows x64 and ARM64 CI covered path identity, Unicode
and literal names, successful I/O, collision refusal and output-failure
preservation. Stable [v0.18.0](https://github.com/szTheory/muhtari/releases/tag/v0.18.0)
shipped from `ac4ee132449f82848da1db493c428f78d463d6cd`; exact-source main CI
[44606205865](https://github.com/szTheory/muhtari/actions/runs/44606205865),
Release [44606205880](https://github.com/szTheory/muhtari/actions/runs/44606205880),
all 20 assets and latest-install passed. The work preserves public API 8, ABI 1,
serialized state, emulated behavior and the three deliverables. See the
[audit](milestones/v11.0-MILESTONE-AUDIT.md), [requirements](milestones/v11.0-REQUIREMENTS.md)
and [phase records](milestones/v11.0-phases/).

The CI review found Windows ARM64 to be the long pole, with its independent-base
quality comparison taking about 26 minutes in the final main run. Queue delay
was about ten seconds. The recent samples and absence of per-test timings do not
support a safe coverage-preserving change to workflow structure, cache policy or
deadlines. Cheap native checks ran before hosted acceptance; `act` parsed the
workflow but stopped at its first-run image prompt before launching a container.
See the [source-qualified CI/CD review](milestones/v11.0-MILESTONE-AUDIT.md#cicd-efficiency-review)
and [maintainer runbook](../docs/maintaining.md#local-github-actions-preflight).

Further feature returns are narrower after the shipped trace, but the project
is not complete. Do not turn the 201 unevaluated pinned-title rows into a bug
queue: untested is unknown, and current owned samples mostly prove boot or
model behavior. GameDrive remains NO-GO pending an authoritative stream profile,
a lawful independent PCM oracle and finite resource facts. Broader tracing,
scripting, AI/TAS and browser/player work remain deferred or sibling-owned.
Preserve the nine v3.0 requirements and the original Phase 12/14 host and
remote stops.

## Completed — v12.0 first-use readiness

v12.0 shipped in stable [v0.18.1](https://github.com/szTheory/muhtari/releases/tag/v0.18.1)
on 2026-11-20. Player, runner and C-host first-use paths now match the current
release; the installed C quickstart builds from the release archive through
CMake and pkg-config and checks a known frame/audio result. The work preserves
the three deliverables, public API/ABI, package format and emulation behavior.
PR #85 and release PR #86 merged; current-main CI, Release and latest-install
verification passed. The [v12.0 audit](milestones/v12.0-MILESTONE-AUDIT.md)
records exact-source receipts, remaining follow-ups and the measured CI/CD
review. No owner-device or RetroArch host result is claimed.

## Completed — v13.0 CI turnaround

The Windows ARM64 baseline attributes about 25–27 minutes to the independent-base
step. Publisher fault controls account for 13–14 minutes per sampled base.
The evidence supports retaining the current workflows and documenting where
to profile next. PR [#91](https://github.com/szTheory/muhtari/pull/91) delivered the runbook. Main CI and Release evaluation
passed, and the current stable [v0.18.1](https://github.com/szTheory/muhtari/releases/tag/v0.18.1) package verified.
See the [v13.0 audit](milestones/v13.0-MILESTONE-AUDIT.md).
Archive PR [#92](https://github.com/szTheory/muhtari/pull/92) merged. Its
[main CI](https://github.com/szTheory/muhtari/actions/runs/49390883613) and
[Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49390883742)
passed. Release evaluation found no new package target.

## Completed — v14.0 gameplay replay qualification

The [qualification](milestones/v14.0-phases/35-qualify-one-finite-gameplay-replay/35-QUALIFICATION.md) pins BOMB MAN 7800 v1.0 TIA and a
315-frame script. ProSystem confirmed a bomb on the vacated P1 spawn
tile only with the intended input. Reuse of the exact ROM as a shared
fixture requires appropriate permission. The [audit](milestones/v14.0-MILESTONE-AUDIT.md) records
normal documentation delivery. The archive merged through [PR #94](https://github.com/szTheory/muhtari/pull/94).
Its main CI passed and Release evaluation found no new package target.
[Main CI](https://github.com/szTheory/muhtari/actions/runs/49418041326) · [Release](https://github.com/szTheory/muhtari/actions/runs/49418041409)

## Completed — v15.0 Windows ARM64 publisher control profiling

The existing publisher controls now report elapsed times for setup and its
fault groups in normal CI. Rehearsal lifecycle and attestation account for
about 93% of the comparable Windows ARM64 profiles. The measured decision
keeps the harness and its release coverage. The [audit](milestones/v15.0-MILESTONE-AUDIT.md)
records green delivered main CI and Release evaluation. Stable v0.18.1 remains
available with independently verified assets and latest installation.

## Completed — v16.0 Nightly signal and first-use checks

The Nightly property job had no result from 2026-10-29 to 2026-12-15: it hit
its job cap every night and the report left it out. One complete hosted run
([49471579094](https://github.com/szTheory/muhtari/actions/runs/49471579094))
passed all eight properties at 10,000 cases; the per-test scale (49) and job cap
(38 minutes) come from it and stay provisional. A failed or cancelled property
job now fails the nightly report; it is not a required merge check. The same
milestone closed the three v12.0 first-use check gaps. PR
[#98](https://github.com/szTheory/muhtari/pull/98) merged with green main CI
[49573603421](https://github.com/szTheory/muhtari/actions/runs/49573603421) and
Release [49573603426](https://github.com/szTheory/muhtari/actions/runs/49573603426);
no package was cut. See the [audit](milestones/v16.0-MILESTONE-AUDIT.md).

## Completed — v17.0 digest minutes and testing-doc budget

The digest reports timed runner minutes and the count of jobs it leaves out.
The testing guide now describes the Nightly pull-request jobs accurately and
has 238 bytes of headroom after the subsequent CI classifier change in PR
[#102](https://github.com/szTheory/muhtari/pull/102). The v17.0 archive passed
main CI and Release evaluation. Stable v0.18.1 remains the latest package.
See the [audit](milestones/v17.0-MILESTONE-AUDIT.md) and
[archive](milestones/v17.0-ROADMAP.md).

## Completed — v18.0 gameplay replay

The pinned smasteroids sample has a portable CI replay for one projectile.
ProSystem verified the positive and input-omission outcome. PR #103
merged with green main CI and Release evaluation.
The planning-only archive push passed the light CI path and Release
evaluation. Stable v0.18.1 remains the latest package.
[Audit](milestones/v18.0-MILESTONE-AUDIT.md) ·
[Archive CI](https://github.com/szTheory/muhtari/actions/runs/49661258820)

## Completed — v19.0 SuperGame gameplay

SuperGame Motion verifies a repeatable P1 Right action through the
SuperGame RAM profile, with a neutral-input control. ProSystem confirmed
the visible outcome. Native and Wasm CI cover the exact fixture, and main
CI and Release evaluation passed. The pinned doublebuffer qualification
retains its boot evidence and its player-action NO-GO.
[Audit](milestones/v19.0-MILESTONE-AUDIT.md) ·
[Compatibility evidence](../docs/compatibility.md#gameplay-replay)

## Completed — v21.0 play-session qualification

The standard BOMB MAN 7800 v1.0 replay reproduces one P1 bomb placement
and its omission, with matching continuation pictures and final state
after loading the call-280 snapshot on the current runner. The guide
documents the bounded local check and exact release identity.
[Replay guide](../docs/bomb-man-replay.md) · [Audit](milestones/v21.0-MILESTONE-AUDIT.md)

## Completed — v26.0 title blocker search

Selected by the owner, 2026-12-16. Run short scripted play checks
on a few locally held titles from distinct board types, on the runner and the
released reference. Rank the differences by player impact and whether an
independent source can say which side is right. Scope a correction only for a
case that has one. The player outcome is a game that works where it did not,
or a documented account of what was verified. Pinned-list rows cannot be
marked passing under the existing ledger rule, so that count stays at 0 of 204.
Commercial media stays local.

Strongest alternative: research a source-backed timing rule for the two-call
Choplifter startup lead and test it with an owned diagnostic. It targets a
known difference, and may end without a change if documents do not settle it
and no console measurement is authorized. Prefer it if the owner wants the
Choplifter landing resolved first.

Phase 58 outcome, 2026-12-16: five titles across five board types ran on both engines and none was
blocked. No difference blocks play, and the selected case is none: no independent source shows the
runner wrong ([comparison](milestones/v26.0-phases/58-tune-up-and-compare-titles/58-COMPARISON.md)). The largest
difference is Ms. Pac-Man starting play 13 calls later on the runner. The Choplifter startup-timing
alternative keeps its place as strongest alternative. Promote it, together with the pacing
differences, when a console recording or an attributed cycle count with an owned diagnostic can
separate the timing models.

## Recommended next — sweep the held pinned titles for a blocker

Proposed 2026-12-16; not selected. Five titles found no blocker, and most
pinned rows are still unevaluated. Run every locally held pinned title once on
the runner with a bounded script and class each by how far it gets: loads,
draws, changes, makes sound, responds to input. Compare the failures with the
released reference, then correct the largest group an independent source can
decide. The player outcome is a named fault fixed, or counts that show where
the gaps are. Media stays local, and ledger rows keep the existing rule.

Strongest alternative: shorten CI. Each native job builds and tests the
candidate and then the base commit, and the Windows ARM64 job took 45 minutes
in the v26.0 delivery run. Prefer it if waiting on CI is the larger cost.
It starts with measuring how often a base result from `main` could be reused
([seed](seeds/SEED-015-docs-only-ci-lane.md)). The Choplifter timing question
still waits for a console recording or an attributed cycle count.

## Where more work pays off

Muhtari has a C library, runner and libretro core, with tested first-use paths
and deterministic evidence for specific hardware profiles and homebrew
actions. The v20.0 input-response measurements found no avoidable core delay
in the two scoped scenes. The pinned 204-entry title ledger has no verified
passes and no observed failures, with 201 unevaluated and three skipped.
That leaves substantial uncertainty about ordinary play. More synthetic checks
on already qualified paths have diminishing returns unless they answer a
specific question about a title, a consumer or a regression.
[Project status](../docs/status.md) · [Title ledger](../docs/compatibility.md) ·
[v20.0 audit](milestones/v20.0-MILESTONE-AUDIT.md)

As of 2026-12-15, the open GitHub issue list contained only the maintenance
digest. The repository has verified consumer paths and sibling integrations,
with limited direct evidence about which title or workflow users most want
next. The ranking below is a product judgment. Re-rank when a player or
integrator brings a reproducible problem.
[Open issues](https://github.com/szTheory/muhtari/issues?q=is%3Aissue+is%3Aopen) ·
[Consumer evidence](research/next-milestone/CONSUMERS.md) ·
[First-use review](research/next-milestone/2026-11-19-first-use-readiness-review.md)

## Completed — v22.0 Practice-reset qualification

A headless host can reset and undo the position in the exact first-party
SuperGame Motion scene and restore the saved positions through the built
libretro module. Native CI exercises the fixture identity, the writable
cartridge-RAM descriptor, omission and both save/load directions.
[Reproduction](../docs/libretro.md#headless-practice-reset) · [Audit](milestones/v22.0-MILESTONE-AUDIT.md)

## Completed — v23.0 Windows ARM64 CI cost attribution

Publisher rehearsal lifecycle and attestation accounted for about 49% of the
Windows ARM64 independent-base comparison in two comparable main CI jobs.
The current checks remain in place. Revisit this cost when per-case timing
identifies a specific shared operation that can change with equivalent
source, inventory, artifact and fault evidence.
[Decision](milestones/v23.0-phases/53-verify-and-deliver-the-cost-decision/53-DECISION.md) · [Audit](milestones/v23.0-MILESTONE-AUDIT.md)

## Completed — v24.0 Choplifter NTSC rescue qualification

The released reference credited five rescues on the pinned linear NTSC
image. Muhtari boarded four and credited none. Both omission cases held
altitude and stayed uncredited. The one-tap reproducer isolates an earlier
playfield transition difference. The ledger keeps the boot predicate.
[Guide](../docs/choplifter-rescue.md) · [Audit](milestones/v24.0-MILESTONE-AUDIT.md)

## Completed — v25.0 Choplifter NTSC timing and landing diagnosis

A two-call startup shift aligns the first terrain and post-office landmarks.
The loss, boarding and off-pad touchdown differences persist. Releasing
Right eight calls sooner on the original Muhtari route credits three rescues,
with zero on the matched omission. Promote a timing correction only when
a hardware-backed event distinguishes competing explanations and an owned
regression can identify the faulty rule.
The next practice-reset candidate is a named frontend whose integrator can
supply the use case and the address route. The v22.0 headless test is a
positive control for that alternative. Further Windows ARM64 changes
depend on the per-case measurement trigger above.
[Milestone roadmap](ROADMAP.md) · [Scope evidence](research/next-milestone/2026-12-16-v24.0-successor-review.md)

## Near — make compatibility evidence and existing tools useful to consumers

- **Help players choose games with known behavior.** BOMB MAN 7800 supplied
  the first repeatable SuperGame session. The same method isolated a
  Choplifter! linear-cartridge outcome difference for follow-up. Use the
  existing compatibility docs for scoped results and conditions. Select
  later titles for a player or host need and distinct board, region or
  controller coverage.
  [Title ledger](../docs/compatibility.md)
- **Help homebrew developers report and reproduce a failure.** Try a short
  probe → movie → trace recipe on the first unexplained stall, visual
  mismatch or audio issue from a developer or qualified play session. Use
  it to identify the first divergent frame or call. Improve the runner
  or docs only where that case exposes a missing step.
  [Runner reference](../docs/runner.md) ·
  [First-use evidence](research/next-milestone/2026-11-19-first-use-readiness-review.md)
- **Help integrators preserve a player's session.** Take one concrete
  load, input, save or resume gap from an existing frontend or downstream
  package. Pin the shipped core and reproduce the smallest failing boundary.
  Pursue a Muhtari fix for a demonstrated core, libretro adapter or package
  gap. LibFuturo owns its hosts and Playstead owns player workflows. The
  older host stops carry forward.
  [Consumer evidence](research/next-milestone/CONSUMERS.md) ·
  [Standing gates](#qualification-gates-and-standing-exclusions)
- **Improve discovery once there is something specific to show.** Add a
  concise first-play example if a verified session exposes a discovery gap.
  Consider a small showcase if the proposed brand assets and capture rights
  are available and the example helps users choose or start a game.
  [Showcase rights review](research/homebrew-showcase-candidates-2026-11-20.md)

## Qualification gates and standing exclusions

For an accuracy milestone, require one concrete title-blocking 7800 correction
backed by a lawful discriminating input and an independent expected result. Do
not start a measurement-only phase: DLI/HALT questions need a specific
observation and any real-console run remains separately authorized. If no such
counterexample exists, keep that path open rather than inventing a defect.
LibFuturo owns its PAL browser/profile qualification; its current work has not
established a new Muhtari API or package requirement.

Do not implement GameDrive streamed audio unless a future source-qualified
review closes the contract, oracle and resource gaps and the owner separately
accepts the concrete sidecar, public API/ABI and save-state consequences. If
evidence is still missing, retain a no-go and wait for authoritative material;
do not reverse-engineer from or copy the unlicensed sample/encoder repositories.
BupChip remains deferred until its bus command and music-payload format have a
source-qualified profile.

The nine v3.0 gaps remain open: TUNE-06/07, PLAY-01–04 and FRONT-02–04. Keep the
published-core RetroArch/input/battery proof, paired Playstead flow and actual
RetroArch state/rewind/run-ahead results tied to their archived phase records.
The exact diagnostic app request was denied before preflight/content; no retry is
authorized by this planning decision. Resume those claims only under a separately
scoped, newly authorized host/identity-bound action or qualifying external evidence.

The sibling `libfuturo` project implements the core/host interface and a
reference browser consumer using Muhtari. The earlier
[browser-player](seeds/SEED-261030-tt4-browser-libretro-player.md) and
[interface](seeds/SEED-261030-zk3-emulator-interface.md) ideas must be reconciled
with that implementation before proposing another host or interface. Neither
adds a deliverable or UI to Muhtari.

The v15.0 scope check found LibFuturo's browser-host v2.4 marked complete and
its separate core-profiles workstream still awaiting external PAL
qualification. Playstead's latest committed closeout concerned its Phoenix
lane. The reviewed records supplied no new source-qualified Muhtari change
request. The [successor review](research/next-milestone/2026-12-14-v14.0-successor-review.md)
records the inspected revisions and evidence limits.

### Sibling responsibility boundaries — inspected 2026-11-11

Owner-supplied LibFuturo update, 2026-11-13: it reports no demonstrated
Muhtari-side need. Its GabbaBoy MBC1 save/restore work depends on pinned
GabbaBoy, not Muhtari. Muhtari API 8/PAL is committed and locally verified on
macOS arm64; Linux and exact-source hosted qualification remain open. The
Firefox one-attempt failure is inconclusive and no retry is authorized. Current
dirty work is in GabbaBoy and Firefox evidence; no Muhtari-specific code, tests
or docs are dirty. This is owner-provided feedback, not a fresh sibling checkout
inspection or a new qualification claim.

Read-only inspection of LibFuturo's local checkout found an implemented
`libfuturo::web` Emscripten package, a direct Muhtari C adapter, and a JavaScript
browser consumer with rendering, keyboard input, audio, lifecycle and IndexedDB
battery persistence. Its browser-host v2.0 audit records passing local pinned
Chrome NTSC diagnostic qualification; current-source hosted qualification,
broader browser/game support and browser snapshots remain unclaimed. Its saved
v2.1 browser PAL work has now advanced into Phase 6 implementation in the
primary checkout. The successor inspection at local commit `a295baa` distinguishes
committed profile-set/contract work from dirty consumer and planning changes;
that is not completed PAL browser acceptance. Recent native PAL fixes bind input
hashes to each route log, anchor identity records and validate PAL size
independently of NTSC; Linux/hosted qualification remains open. Shared PROJECT.md
lags workstream closeouts and contains an older snapshot-capability statement.
Read [CONSUMERS](research/next-milestone/CONSUMERS.md) for exact source paths,
commits, evidence classes and recheck triggers. These are local source findings,
not a published LibFuturo release claim.

| Project | Responsibility |
|---|---|
| Muhtari | Atari 7800 machine behavior, deterministic timing/audio/input/state/battery semantics, C API, runner, libretro adapter, and core portability/release artifacts. |
| LibFuturo | Cross-core contract, Muhtari-to-`lf_*` adapter, native/browser SDK packaging, reference hosts and consumer qualification; browser devices, scheduling, lifecycle and persistence in its host. |
| Playstead | Player library, application UI, delivery and progress policy, and its own integration with a qualified host. |
| twentysixhundo | Atari 2600 emulation. |

Muhtari's published Emscripten ZIP exposes `retro_*` for libretro consumers.
LibFuturo's current browser path instead acquires pinned Muhtari source, links
`muhtari::muhtari` with its adapter, and builds a consumer of `lf_*`; it does not
consume that ZIP. These are separate interface routes over the same machine
implementation. Retain libretro support; no new shared ABI, package migration
or dependency is selected by this inspection. Put browser product work in
LibFuturo and promote Muhtari work only for a concrete core/API/portability gap.

Inspection sources in the sibling checkout: `docs/browser-host.md`,
`CMakeLists.txt` web build block, `cmake/MuhtariProbe.cmake`,
`src/muhtari_adapter.c`, `tests/web-consumer/`,
`.planning/workstreams/browser-host/milestones/v2.0-MILESTONE-AUDIT.md`, and
`.planning/workstreams/browser-host/MILESTONE-CONTEXT.md`. No sibling edits,
builds, host runs or CI were performed.

### Current sibling check — inspected 2026-11-20

Read-only inspection at LibFuturo commit
`cef893e39ad5e4c5aa9b09bf37059b12bf1f2883` found a dirty checkout with active
changes across several independent workstreams. The browser-host workstream is
v2.2, stopped at its single Firefox trusted-input attempt; a local harness
ordering fix passed its regression checks, but the browser was not retried and
HOST-10/VERIFY-05 remain unqualified. A separate Nov 19 LibFuturo review routes
its next independent work to that project. This confirms browser-host and
player work remain sibling-owned; it does not establish a Muhtari API/package
gap or browser qualification. The inspection read the sibling state and review
only; it did not change files, run checks or touch the dirty work.

The older November findings remain historical. The December boundary recheck
found LibFuturo developing its own Muhtari macOS reference host and Playstead
retaining the player and continuity work. Atari 2600 remains in twentysixhundo.
See the [current successor review](research/next-milestone/2026-12-14-v13.0-successor-review.md).

## Mid — fix demonstrated accuracy and interoperability gaps

- **Make a named game or homebrew profile work.** Pick a concrete player or
  developer blocker exposed by the near-term work. Require a lawful
  discriminating fixture and an independent expected outcome for timing,
  mapper, audio or controller changes. For additional hardware, require an
  authoritative profile and bounded resource cost. GameDrive's current
  disposition is no-go and BupChip still lacks a qualified profile.
  [Accuracy gates](#qualification-gates-and-standing-exclusions) ·
  [GameDrive qualification](milestones/v8.0-phases/24-qualify-the-gamedrive-audio-contract/24-QUALIFICATION.md)
- **Improve continuation and responsiveness where players can feel it.**
  Use a reproducible save inconsistency, dropped input, frame pacing failure
  or audio underrun to locate the responsible boundary. The v20.0 core
  measurements do not measure a display, controller or host latency.
  Host scheduling, rewind and run-ahead need evidence from their own
  configured routes before any compatibility promise.
  [Input-response audit](milestones/v20.0-MILESTONE-AUDIT.md) ·
  [Host ownership](#sibling-responsibility-boundaries--inspected-2026-11-11)

## Long — a dependable 7800 core with an explicit support target

- **Define a finite player promise.** If the play-session work demonstrates
  demand and a sustainable method, agree on a named title/profile set and
  the meaningful play and continuity evidence required for each claim.
  Use it to guide releases and decide which unresolved compatibility
  problems justify continued feature work.
  [Completion criteria](../docs/status.md#what-counts-as-done)
- **Expand developer tools or ports when a user can name the need.** Full
  recording, TAS, scripting and inspection build on the current movie
  and trace tools when an actual workflow needs more. Handheld targets
  require a named consumer and measured frame-time and power budgets.
  Reuse family tooling when a local trial shows the gain. Atari 2600
  remains with twentysixhundo.
  [States and movies](seeds/SEED-002-states-and-movies.md) ·
  [Future tooling and port seeds](seeds/)

## Decision log

| Date | Change | Why |
|---|---|---|
| 2026-10-15 | Set initial horizons; keep browser WebAssembly as SEED-008 | Owner ranked efficient browser play highly; three-deliverable architecture keeps UI in hosts. |
| 2026-10-21 | Promoted v2.0 whole-library scope with tune-up first | Owner approved 27 requirements and seven phases; library breadth preceded browser work. |
| 2026-10-29 | Promoted v3.0 Playstead-ready play and states | Owner prioritized player access and safe states over AI/TAS; actual paired Playstead proof remained separate. |
| 2026-11-10 | Closed v3.0 with nine requirements deferred and selected WebAssembly core portability for v4.0 | Phase 13 passed; Phase 12's exact app permission request was denied before any diagnostic and Phase 14 host proof remains absent. Continuing offline core work preserves the evidence stops without freezing independent development. |
| 2026-11-11 | Removed Atari 2600 emulation from Muhtari's future scope and retired SEED-006 | The owner started the separate `twentysixhundo` project for that system; Muhtari remains focused on Atari 7800. |
| 2026-11-11 | Recommended one YM2151/XM audio profile after bounded specialist fan-out and adversarial review | Loader refusal is concrete; no current accuracy defect or new LibFuturo API/package need is established. Preserve mono output, legal diagnostics, compatibility decisions and independent source-qualified acceptance. Adopted as shipped v6.0. |
| 2026-11-13 | Selected v7.0 Souper mapper-only support after consumer, hardware and adversarial review | TailChao explicitly released the mapper for other developers, Muhtari refuses its declaration, and a public mapping example enables generated acceptance. Keep claims to the published mapper model; exclude BupChip and named-game compatibility. LibFuturo's PAL/browser work remains sibling-owned. |
| 2026-11-14 | Closed and archived v7.0 locally; left successor scope unselected | All eight requirements and both phase verifications pass. One `unknown` workspace record was acknowledged and deferred, with 49 prior acknowledgments carried forward. This does not claim publication, push, merge or tag. |
| 2026-11-14 | Refreshed successor candidates after v7.0 | GameDrive documents useful streamed-audio commands, but its unlicensed encoder and missing timing contract leave a new sidecar/API/state surface unqualified. BupChip's licensed renderer still lacks a public bus/media profile. Recommend holding scope selection until the API consequence is accepted and one profile has independent generated acceptance, or a real gameplay counterexample appears. |
| 2026-11-15 | Selected v8.0 GameDrive contract qualification; reconciled v7.0 shipping | Firmware 26.01.2266 adds a potential ADPCM glitch fix and ADPCM save/load support, but the full stream/PCM oracle contract remains unproven. v7.0 is merged; v0.15.0 remains an unpublished draft pinned to the failing exact source. Keep implementation and its compatibility decision out of v8.0. |
| 2026-11-15 | Closed v8.0 with GameDrive implementation readiness NO-GO and left successor scope open | The authoritative stream timing/framing profile, legal independent PCM oracle and finite resource facts remain incomplete. Reopen only with those sources or a lawful reproducible title-blocking 7800 defect; preserve existing host, remote and exact-source release stops. |
| 2026-11-15 | Delivered the v8.0 archive through PR #69 and refreshed the successor recommendation | Main CI passed on the merge commit and Release skipped package publication; no jobs were cancelled and the audit has no open items. GameDrive remains NO-GO, v0.15.0 remains unpublished, and no successor scope is selected. |
| 2026-11-16 | Shipped v9.0, archived it, and reconciled the current main baseline | Exact-source CI 43801428495 and Release 43801428444 passed for v0.16.0. Archive PR #75 receipts 43854355858/43854356086 and current PR #76 receipts 43866551295/43866551368 are recorded separately; both main CI runs queued immediately and had Windows ARM64→WASM32 critical paths, with no required-CI cancellations. One report-only Nightly property job was cancelled at its configured cap. Two comparable main observations and no per-case profile support no timeout, cache, topology or coverage change; see the Phase 26 tune-up report. |
| 2026-11-16 | Re-ranked and selected the successor after reviewing the owner's gameplay feedback and future-roadmap question | No player-blocking defect is established, GameDrive remains unqualified, and the pinned title count is not a bug queue. The owner selected one bounded headless trace slice from SEED-004 as a buildable developer capability; the strongest player-centered alternative remains a small lawful gameplay replay set with independent outcomes. Broader tool work still needs demonstrated users. |
| 2026-11-18 | Reconciled the v10.0 archive, refreshed the successor recommendation and selected v11.0 | v10.0 shipped as v0.17.0 and PR #80 archived it. The trace exposed one safe but user-visible Windows path false-positive; the owner selected end-to-end explicit extended-path support and correction of the deferred-register counts during tune-up. A clear refusal was the lower-risk alternative. A finite gameplay set remains unready without named lawful inputs and independent outcomes. |
| 2026-11-19 | Shipped and archived v11.0; refreshed the successor recommendation | v0.18.0, exact-source main CI/Release and latest-install passed. Windows ARM64 and its independent-base comparison are measured cost centers, but no per-test profile supports a safe shortcut. Prefer one lawful gameplay replay scenario when its fixture rights and independent outcome are qualified; otherwise keep scope unselected. |
| 2026-11-19 | Selected v12.0 first-use readiness after the owner prioritized product maturity and approachable onboarding | Current source inspection found a README that stops at the test card, stale Phase 25 links, and persona horizons that predate the current product. Refresh user jobs and verify first-use paths for RetroArch, the runner and the installed C package; keep gameplay replay next until its rights/oracle gate closes. Mid/Long remain directional: accuracy and hardware need qualified sources/fixtures, while tools and ports need demonstrated users and measured budgets. |
| 2026-11-20 | Reconciled v12.0 shipment and refreshed v13.0 successor candidates | v0.18.1 and the three first-use paths are now shipped and checked, so onboarding is complete for this slice. Reaffirm one finite gameplay replay qualification as the player-facing candidate, gated on lawful fixture rights and an independent outcome; retain bounded Windows ARM64 profiling as the strongest alternative because repeatable time is measured but no safe optimization is isolated. Mark the Nov 11 consumer review historical because its YM2151 recommendation shipped in v6.0. See the [2026-11-20 successor review](research/next-milestone/2026-11-20-successor-review.md). |
| 2026-11-20 | Re-ranked after the owner's commercial-gameplay feedback | The owner reports playing commercial games without issue; this is firsthand but has no named titles or test details, so it lowers urgency without changing compatibility claims. Recommend maintenance and no new feature milestone until a concrete need appears. Keep finite gameplay evidence and Windows ARM64 profiling as long-term candidates; list the four narrow v12 follow-ups separately. See the [successor review](research/next-milestone/2026-11-20-successor-review.md). |
| 2026-11-20 | Prioritized CI turnaround and recorded longer-term adoption and code-quality directions | The owner reports commercial games work in personal use and sees no current accuracy issue; this lowers urgency without changing compatibility claims. The owner prioritizes Windows ARM64 CI improvement, wants finite gameplay replay next, and requests ongoing code-craft kaizen, a lawful visual showcase and a companion website. Sequence the measured CI target first, keep user-facing replay next, and make the site conditional on purpose, content rights and upkeep. See the [successor review](research/next-milestone/2026-11-20-successor-review.md). |
| 2026-12-14 | Delivered v13.0 and refreshed the successor recommendation | The base publisher controls are the strongest maintainer timing lead. Recommend one finite gameplay replay qualification while keeping fixture rights and the independent outcome as entry gates. |
| 2026-12-14 | Selected v14.0 gameplay replay qualification | The owner chose to qualify one replay before making an implementation decision. Publisher harness profiling remains an alternative for a later milestone. |
| 2026-12-14 | Closed v14.0 and refreshed the successor choice | The independent gameplay result passed. Permission still gates fixture reuse. Windows ARM64 case-group profiling is the next recommended scope. |
| 2026-12-14 | Selected v15.0 Windows ARM64 publisher control profiling | Profile the existing harness in phase 36. Verify a narrow improvement or record why the evidence supports keeping the harness in phase 37. |
| 2026-12-15 | Delivered v15.0 and refreshed successor options | Lifecycle and attestation dominate the publisher case. Retain its coverage and consider narrow first-use verification next. The qualified replay requires exact fixture permission. |
| 2026-12-15 | Re-ranked the Nightly property job above the first-use gaps | Every scheduled execution since 2026-10-29 hit the cap, so the 10,000-case properties give no result. SEED-010 names the next tune-up as its revisit point. |
| 2026-12-15 | Selected, ran and closed v16.0 | The owner followed the recommendation. One complete hosted run set provisional bounds, property failures now reach the report, and the three first-use gaps closed. Hold the next scope until the first scheduled nightlies test the cap. |
| 2026-12-15 | Reconciled v17.0 and refreshed the successor recommendation | The digest and testing guide work is complete. Recommend one bounded replay using the pinned 7800basic sample and review Nightly separately as results arrive. |
| 2026-12-15 | Selected v18.0 Gameplay replay | Qualify one independently observable `smasteroids` input effect and automate it if it qualifies. |
| 2026-12-15 | Delivered v18.0 | The CI replay covers the qualified projectile. Review delivery feedback and scheduled Nightly next. |
| 2026-12-15 | Reconciled the v18.0 successor | Archive CI verified the light path. Review scheduled Nightly during routine maintenance and measure the RetroArch dependency before promoting a CI milestone. SuperGame gameplay remains the strongest feature alternative. |
| 2026-12-15 | Selected v19.0 SuperGame gameplay | Qualify one SuperGame+RAM player action. Keep Nightly follow-up independent and retain future candidates for responsiveness, cheats, and software quality. |
| 2026-12-15 | Delivered v19.0 | The first-party SuperGame+RAM action qualified and merged with native and Wasm coverage. Keep the scheduled Nightly review independent. The recent RetroArch queues support keeping the current required CI path. |
| 2026-12-15 | Reconciled the v19.0 archive and ranked v20.0 candidates | Archive CI and Release evaluation passed. Recommend a bounded input-response baseline using the qualified replay and an owned diagnostic. Keep one host-managed cheat as the strongest feature alternative and review scheduled Nightly independently. |
| 2026-12-15 | Selected v20.0 Input-response baseline | Use a first-party diagnostic and the qualified SuperGame replay to measure the response. Keep host-managed cheats as a later candidate. |
| 2026-12-15 | Delivered v20.0 and ranked the next candidates | Verified input response on two scenes through the native and Wasm paths. Recommend one reversible host-managed practice edit, subject to a proven address route. Keep CI and scheduled Nightly follow-up separate. |
| 2026-12-15 | Re-ranked the four product horizons | A meaningful play-and-continue session offers more evidence for players than another synthetic feature check. Keep practice reset as the offline fallback and review CI/Nightly independently. |
| 2026-12-15 | Selected v21.0 play-session qualification | Start with the standard BOMB MAN 7800 release, one solo gameplay sequence and a continuation comparison where feasible. Keep bytes local and report the exact blocker if qualification stops. |

| 2026-11-10 | Completed the offline v4.0 core slice; retain ship and real-browser work as distinct next decisions | All five scoped requirements and integration flows passed locally; measured SDK results are explicitly headless and emulated. |
| 2026-12-15 | Delivered v21.0 and ranked the next candidates | One local play sequence and continuation passed. Recommend a reversible practice reset with the first-party scene. Windows ARM64 independent-base work is the strongest maintenance alternative if comparable timing isolates removable cost. |
| 2026-12-15 | Rechecked priorities at the next milestone boundary | Archive CI and Release evaluation passed. The calibrated scheduled Nightly passed, and current sibling work supplied no Atari 7800 address-route evidence. Keep the practice-reset recommendation pending owner selection. |
| 2026-12-16 | Selected v22.0 practice reset | The first-party scene and existing libretro descriptor make a bounded offline qualification possible. Windows ARM64 CI profiling remains conditional on a specific measurable cost. |
| 2026-12-16 | Delivered v22.0 and refreshed the successor choice | The headless practice reset and state checks passed. Recommend one bounded Windows ARM64 timing investigation. A named frontend route is the strongest product alternative when there is an integrator need and exact address evidence. |

| 2026-12-16 | Selected v23.0 Windows ARM64 CI cost attribution | Reviewed v22.0 closeout and worktree state before opening the successor. Use existing measurements to narrow one cost and require repeatable savings and equivalent checks for any change. |
| 2026-12-16 | Reconciled v23.0 and recommended a Choplifter! rescue qualification | Delivery and archive passed. The previously played NTSC dump matches the pinned linear cartridge and the ledger currently checks only boot. Keep the frontend practice reset conditional on route evidence. |
| 2026-12-16 | Selected v24.0 Choplifter NTSC rescue qualification | Establish one reference rescue with an omission control, then compare Muhtari and publish the bounded result or blocker. |
| 2026-12-16 | Reconciled the v24.0 archive and ranked v25.0 candidates | The same NTSC replay credits a rescue in the reference and misses the pad in Muhtari. Prefer a bounded diagnosis with a causal control. Promote frontend practice reset once a named consumer and address route are available. |
| 2026-12-16 | Closed v25.0 and recommended a title-blocker search | The startup shift does not explain the Choplifter landing, and no hardware-backed rule selects a correction. Reconsider the Choplifter rule when a source or measurement distinguishes the two models. |
| 2026-12-16 | Selected v26.0 title blocker search | 201 of 204 pinned rows are unevaluated and no player-blocking defect is named. A short comparison across board types can produce either a fixable case or documented results. The Choplifter timing rule stays the alternative until a source or measurement distinguishes the models. |
| 2026-12-16 | Opened v25.0 | The owner selected the Choplifter NTSC diagnosis. Start with a short baseline, then test whether aligning the replay at startup changes pickup or touchdown. |
| 2026-12-16 | v26.0 title comparison selected no case | Five titles ran on the runner and the released reference. Differences are pacing and cosmetic; the two with a hardware document support the runner. Keep the pacing and Choplifter timing questions until a console recording or attributed cycle count exists. |

## Debt and triggers

- SEED-007 tune-up is the first phase of every milestone after v1.0; use measured
  inputs rather than repeating unsupported timeout/cache hypotheses.
- v3.0 host acceptance gaps and the Playstead paired flow remain deferred; this
  closeout renewed no host or remote allowance.
- COST-01 monthly totals, WR-01 delayed-release base selection, advisory property
  calibration, historical optional reviews and hardware/HSC limits retain their
  source dispositions in the archived v3.0 audit and earlier milestone records.
- SEED-003 accuracy, SEED-005 low-power ports and SEED-002/004 tooling keep their
  existing promotion triggers. SEED-006 is retired; Atari 2600 emulation belongs
  to `twentysixhundo`.
- v12.0 addresses a bounded documentation debt: the README/status page contain
  stale Phase 25 links, the player quick start stops at the test card, and the
  persona/JTBD horizons need reconciliation with current deliverables. Keep
  future comment and documentation cleanup tied to a concrete user journey or
  correctness issue; do not create a catch-all style sweep.

| 2026-11-10 | Promoted v5.0 downloadable Emscripten libretro packaging after successful v4.0 publication | Three specialist reviews and an adversarial synthesis identified the concrete CI-artifact-only gap; local package/release integrity preparation advances browser integrators without UI or renewed host authority. |

| 2026-11-11 | Closed v5.0 shipping and held successor selection for cross-project feedback | v0.13.1 public-byte verification and current-main CI passed. LibFuturo implements consumer/browser routes; its qualification and adoption gaps remain separate from Muhtari core scope. |

| 2026-11-12 | Completed and archived the qualified YM2151 milestone locally; shipping is next | All nine requirements, both phases and actual native/Wasm/package consumers pass; original host stops and unaccepted platform/hardware claims remain unchanged. |
