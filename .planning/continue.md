# Current continuation — v26.0 archived

v26.0 delivered in PR #120 with passing main CI and Release evaluation. No
case was selected and the core is unchanged. No milestone is selected. The
[roadmap](PRODUCT-ROADMAP.md) records the recommendation and its alternative.
[Audit](milestones/v26.0-MILESTONE-AUDIT.md)

Resume with `/gsd-new-milestone`. Existing live host and manual remote
stops apply.

## Historical continuation — v25.0 archived

The diagnosis shipped in PR #118 with passing main CI and Release
evaluation. No milestone is selected. The
[roadmap](PRODUCT-ROADMAP.md#completed--v260-title-blocker-search)
records the recommendation and its alternative.
[Audit](milestones/v25.0-MILESTONE-AUDIT.md)

Resume with `/gsd-new-milestone`. Existing live host and manual remote
stops apply.

## Historical continuation — v24.0 delivered

The Choplifter! NTSC rescue comparison is published and archived. The
reference credits five rescues and Muhtari credits zero on the same
route. Both matched controls stay airborne and uncredited.
[Guide](../docs/choplifter-rescue.md) · [Audit](milestones/v24.0-MILESTONE-AUDIT.md)

The [successor review](research/next-milestone/2026-12-16-v24.0-successor-review.md)
records the scope choice and the delivery and workspace reconciliation.

## Historical continuation — v23.0 delivered

Both phases and all requirements passed. The existing comparison stays in
place after publisher lifecycle and attestation accounted for about 49% of
the Windows ARM64 independent-base step. Main CI and Release evaluation
passed on the reviewed merge tree.
[Decision](milestones/v23.0-phases/53-verify-and-deliver-the-cost-decision/53-DECISION.md) · [Delivery](milestones/v23.0-phases/53-verify-and-deliver-the-cost-decision/53-DELIVERY.md) · [Audit](milestones/v23.0-MILESTONE-AUDIT.md)

The v24.0 successor review reconciled the receipts and workspace before
selection. [Review](research/next-milestone/2026-12-16-v23.0-successor-review.md)

## Historical continuation — v22.0 delivered

The headless host verifies a reversible practice reset in first-party
SuperGame Motion through the writable cartridge-RAM descriptor. Main CI
and Release evaluation passed on the reviewed merge tree.
[Reproduction](../docs/libretro.md#headless-practice-reset) · [Audit](milestones/v22.0-MILESTONE-AUDIT.md)

The [successor review](research/next-milestone/2026-12-16-v22.0-successor-review.md)
records the Windows ARM64 recommendation. Existing live host and remote stops apply.

## Historical continuation — v21.0 delivered

The standard BOMB MAN 7800 replay and fixed-call snapshot continuation passed. Main CI and Release evaluation passed on the reviewed merge tree.
[Replay guide](../docs/bomb-man-replay.md) · [Audit](milestones/v21.0-MILESTONE-AUDIT.md)

The [successor review](research/next-milestone/2026-12-15-v21.0-successor-review.md)
records the scope choice and the passing calibrated
[scheduled Nightly](https://github.com/szTheory/muhtari/actions/runs/49717229759).

## Historical continuation — v15.0 selection

The owner approved Windows ARM64 publisher control profiling. Phase 36
measures setup and the existing publisher fault-control groups. Phase 37
delivers a verified improvement or records why the measured evidence supports
keeping the harness as it is. See the archived [roadmap](milestones/v15.0-ROADMAP.md)
and [requirements](milestones/v15.0-REQUIREMENTS.md).

Context can be cleared. Run `$gsd-discuss-phase 36` from the canonical root
checkout. The agent owns baseline and CI receipt checks. Original Phase 12/14
host and remote stops remain binding.

## Historical continuation — v8.0 selection

The selected milestone is **v8.0 — GameDrive streamed-audio contract
qualification**. It has two phases: Phase 23 measures the current release/CI
baseline and checks cheap applicable preflights; Phase 24 qualifies source
facts, lawful generated-fixture and independent-audio-oracle feasibility,
resource bounds, and public compatibility consequences. A documented no-go is
valid if the contract cannot be established. No audio implementation, sidecar
API, API/ABI or state-format change is selected.

Context can be cleared. Run `$gsd-autonomous` from the root session to execute
Phases 23–24 through a go/no-go recommendation. Stop before a future
implementation or public compatibility choice that needs owner approval.

v7.0's local closeout remains historical. The implementation merged in PR #63;
PR #65 fixed the Wasm32 test-stack failure and its full PR CI passed. The v0.15.0
tag/draft still identifies the failed source and remains unpublished; see the
[shipping receipt](milestones/v7.0-SHIP.md). No tag retarget or other release
identity change is in scope. Original Phase 12/14 host, remote and identity stops
remain binding.

Do not use `$gsd-progress` to reconstruct archived phase counts: OpenGSD 1.20.0
reports archived phases 19–20 as absent from the active phase index. Saved
STATE/ROADMAP records remain authoritative; see the reproduced limitation in
[LESSONS.md](LESSONS.md#opengsd-progress-over-archived-milestones-2026-11-13).

The sections below preserve historical v7.0 kickoff and cross-project scoping
provenance; they are not the current scope choice.

The active v8.0 position is recorded in STATE, ROADMAP and REQUIREMENTS.
[State](STATE.md), [milestone audit](milestones/v6.0-MILESTONE-AUDIT.md) and
[Phase20 evidence](milestones/v6.0-phases/20-complete-ym2151-homebrew-sound/20-COST-EVIDENCE.md)
carry the current result and precise unavailable-platform limits.

The local milestone closeout below predates its release. Original Phase 12/14
denied/spent scopes and all nine deferred v3 requirements stay unchanged. The
frozen kickoff worktree/products and unrelated dirty worktrees remain preserved.
The material below is historical scoping provenance and does not itself start
another milestone.

> Updated by later owner-requested fan-out: the active successor recommendation,
> source-confidence register and next action are now in
> [v7 Souper research](research/next-milestone/v7-SOUPER.md) and
> [the rolling roadmap](PRODUCT-ROADMAP.md). The packet below preserves
> the earlier cross-project feedback context; it is not the current scope choice.

# Muhtari successor milestone — cross-project feedback handoff

> **Historical packet:** this was prepared before the owner supplied LibFuturo's
> response and selected v7.0. The active decision is mapper-only Souper support;
> see [v7 research](research/next-milestone/v7-SOUPER.md) and
> [PRODUCT-ROADMAP.md](PRODUCT-ROADMAP.md). Do not follow the superseded hold/select instructions below.

Prepared 2026-11-11. Continue the existing `$gsd-new-milestone` discussion;
**hold successor selection until cross-project feedback returns**. This packet
uses read-only source, commit, audit and GitHub receipt inspection. No tests,
CI, apps or sibling changes were launched for this assessment.

## 1. Open decision and recommendation

The open choice is **which bounded outcome should become Muhtari's next
milestone**, rather than another project's work. No successor name,
requirements or phases are approved.

**Owner decisions:** `twentysixhundo` owns Atari 2600 emulation; Muhtari's
2600-mode seed is retired. Shared tooling and reproduced lessons remain useful.
Muhtari retains its library, headless runner and libretro deliverables; hosts
own presentation and devices. Cross-project feedback precedes scope selection.

**Updated proposal:** prioritize identifying one discriminating 7800 correctness
gap, then scope a measured accuracy correction or identified homebrew-hardware
slice with an independent oracle. No current title-blocking defect has been
established, so this is a conditional recommendation, not an implementation
commitment. Begin any selected milestone with the proportional recurring
tune-up; avoid another infrastructure-only successor without demonstrated need.

**Strongest alternative:** advance LibFuturo's existing browser PAL/profile
qualification toward useful player access. That belongs there; Muhtari work
would follow only from a demonstrated upstream limitation. Starting another
browser host here would duplicate implemented work.

## 2. Historical v5.0 baseline before v6.0 shipping

[Muhtari v0.13.1](https://github.com/szTheory/muhtari/releases/tag/v0.13.1)
is published: nineteen ZIPs plus SHA256SUMS, including
`muhtari-libretro-emscripten.zip`. The immutable release source's
[Release run](https://github.com/szTheory/muhtari/actions/runs/43105582439)
succeeded, including public-download checksum/attestation verification,
tampered-copy rejection and latest installation. Release PR #52's checks passed.
Non-release fixture-margin PR #53 merged; [current-main CI](https://github.com/szTheory/muhtari/actions/runs/43119220184)
succeeded at the unchanged public main head, including the advisory SDK lane.
**Both public-byte verification and current-main closure are finished.**

The public tuple is API 8, ABI 1, behavior revision 6, state format 1
(`include/muhtari.h`, `src/instance.c`, `src/state.c`). This does not establish
arbitrary cross-build snapshot interchange or qualify LibFuturo's older pins
against this release. Preserve failed/unpublished v0.13.0 separately.

The [final ship receipt](milestones/v5.0-SHIP.md#final-publication-and-current-main-closure--reconciled-2026-11-11)
records commands, exit statuses and source identities. Existing receipts were
rechecked successfully; no publication rerun was needed. Pending-shipping prose
in STATE, milestone and roadmap records has been reconciled locally. Windows
ARM64 remains the observed critical path; no safe cache/topology change follows
from these runs. Documentation changes remain uncommitted; no main commit occurred.

## 3. LibFuturo baseline and remaining browser value

The primary LibFuturo checkout was inspected at `13b2074`; its old-looking
branch name is not evidence of stale code. Shared PROJECT/PRODUCT-ROADMAP,
all three requested workstreams, source and recent commits were read. Review
worktrees were inventoried but not imported. Browser milestone planning is dirty.

Its [browser guide](../../libfuturo/docs/browser-host.md),
[v1.9 audit](../../libfuturo/.planning/workstreams/browser-host/milestones/v1.9-MILESTONE-AUDIT.md)
and [v2.0 audit](../../libfuturo/.planning/workstreams/browser-host/milestones/v2.0-MILESTONE-AUDIT.md)
support the reported progression: local content, keyboard input, paced execution,
Canvas, activated Web Audio and lifecycle handling; then identity-bound
IndexedDB battery save/restore before execution, transaction/refusal/stale-writer
controls and scoped deletion. These are retained local qualification records,
not newly reproduced results.

The boundary is Muhtari v0.11.1/API 8, `muhtari-ntsc-v2`, generated/owned
diagnostic fixtures, pinned Chrome/Linux amd64 in Docker on local macOS arm64.
They establish neither a released player nor arbitrary-game, Safari/mobile,
gamepad, physical audibility, power-loss or Playstead-embedding support.
Current-source v2.0 hosted evidence and branch protection remain unverified.

LibFuturo links `muhtari::muhtari` with its adapter and presents `lf_*`;
Muhtari's downloadable Wasm bundle presents `retro_*`. The former builds pinned
core source and does not consume the latter ZIP. Emscripten appears in both
routes without making them interchangeable packages.

API 8 Linux snapshot and PAL work pin Muhtari v0.12.0. PAL has local source/
relocated-consumer evidence; [Phase 2 verification](../../libfuturo/.planning/workstreams/core-profiles/phases/02-canonical-native-qualification/02-VERIFICATION.md)
still reports native Linux/hosted gaps. Recent commits independently hash actual
PAL input, bind each route's records, anchor log markers and remove assumed
PAL/NTSC size equality. These fix LibFuturo evidence, not demonstrated core bugs.

**Stale/conflicting text:** shared PROJECT still describes browser v2.0 as
underway and an older Muhtari profile as lacking snapshots. Browser STATE now
selects v2.1 PAL planning, while its body retains older next-work text. Prefer
dated workstream evidence; PAL browser completion and current-source hosted
acceptance remain unsupported. The interface is implemented and experimental;
unfinished qualification/adoption is different from an exploratory-only idea.

## 4. Bounded candidates

| Outcome / owner | User value and prerequisites | Smallest meaningful proof / risk |
|---|---|---|
| One 7800 correctness or homebrew-hardware gap / Muhtari | Correct a named scene, sound or unsupported title feature; first obtain reproducible input and lawful independent expectations. | One discriminating fixture/scene and regression through affected deliverables. Risk: fitted/reference behavior mistaken for hardware truth. |
| PAL browser parity / LibFuturo | Extend the existing consumer's useful regional coverage; depends on profile-aware packaging, geometry, cadence, audio and save-capability handling. | Actual pinned-browser PAL output/pacing plus retained NTSC battery flow and PAL unsupported-save refusal. Risk: diagnostic success inflated into gameplay/browser generality. |
| One player session in Playstead / Playstead plus qualified host | Turn existing integration into accessible play; needs a selected host, actual consumer boundary and permitted content. | Load, discriminating input, pause/resume, progress restart and actionable refusal through installed artifacts. Risk: adoption, storage and permission scope exceed a core milestone. |

No demonstrated core/API/package change is currently required by LibFuturo's
PAL/browser plan. Pin upgrades, browser behavior and hosted source/ref binding
are downstream integration/qualification work unless contrary evidence appears.

## 5. Transferable lessons and feedback questions

Recent [Muhtari lessons](LESSONS.md#shipping-consumer-coverage) favor independent
non-silent audio expectations, checking actual downloaded layouts, hashing written
bytes, clean extraction and immutable source-specific receipts. Complete measured
Windows cohorts justify bounded deadlines; censored timeouts do not diagnose
provider load. Incoming sibling lessons remain hypotheses until reproduced here.

The returning session should answer:

1. Which specific game scene/input sequence best separates a guest-machine fault
   from adapter mapping, palette/scaling, pacing or audio presentation?
2. What independent hardware/document/diagnostic oracle distinguishes expected
   behavior from agreement between implementations? Respect permissive-source rules.
3. Does LibFuturo encounter a concrete Muhtari API/package limitation, or only
   missing profile exposure, host UX or qualification? Supply a minimal reproducer.
4. Which battery bytes, machine snapshot state and host revision/acknowledgment
   must survive each restart/restore? Which unsupported combinations must refuse?
5. Which installed-artifact identity/refusal/recovery checks transfer usefully
   across siblings, and which depend on system-specific fixtures or semantics?

## 6. Stops, allowed work and next decision

Phase 12's exact diagnostic-app request was denied before preflight/content;
no retry is authorized. Its host/remote allowances remain spent. Phase 14's
RetroArch save/load/rewind/run-ahead acceptance remains unproved and its host
allowance spent. LibFuturo evidence clears none of these requirements.

Preserve archived attempt-specific no-retry conditions and limits: Phase 12's
applicable 45-second helper, five-second acknowledgment and 50-second wrapper;
[Phase 14's frozen plan](milestones/v3.0-phases/14-proven-frontend-states-and-responsive-play/14-25-PLAN.md)
retains five-minute job, 45+5-second child, 120 presented frames, 64 forward
actions and its unrenewed 296-runner-minute ceiling. Expired dispatch windows,
terminal one-shot diagnostics and expressly prohibited retries stay closed.
Standing local authorization does not override specific no-retry stops.

Independent read-only research and local receipt/docs reconciliation may continue.
No sibling edits, package migration or successor execution follows this packet.
The owner returns feedback, then selects the bounded outcome and owning project.
Safe to clear context: release and verification records are committed. Resume
with `$gsd-new-milestone` plus this handoff and the feedback; no Phase 19 or
Phase 20 command is valid.
