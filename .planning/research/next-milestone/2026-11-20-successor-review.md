---
title: "Successor review after v12.0 shipment"
summary: "Reconciles v12.0, owner priorities for CI and gameplay replay, ongoing code craft, and a future lawful visual showcase and companion website."
read_when: "At the v12.0 closeout and before selecting the next milestone."
updated: 2026-11-20
---

# Successor review — 2026-11-20

**Status:** recommend CI turnaround as the next milestone, finite gameplay replay after it, and code craft as ongoing work; website/showcase remains a researched future direction. Exact v13.0 scope is not yet active.

## Current baseline and consumer needs

v12.0 shipped as stable v0.18.1 from source
`a051a3b3e3da1464c92d1e8084465411cb1f228d`. It made the first-use paths for
players, `muhtari-run` users and C hosts accurate against the release, and added
an installed-package C quickstart. Exact-source CI, Release, publication and
latest-install verification passed. The milestone did not change emulation,
API/ABI or package behavior. See the [v12.0 audit](../../milestones/v12.0-MILESTONE-AUDIT.md)
and [current status](../../../docs/status.md).

The current user-facing routes are now easier to start: RetroArch or another
host plays lawfully obtained content, the runner replays bounded frame input
movies, and C hosts can build against the installed library. These are the
project's three deliverables; window, audio-device and input-device work stays
with hosts. First-use documentation does not establish gameplay compatibility:
the current pinned list still has 201 titles not evaluated and 3 skipped, with
no verified pass in that list. “Not evaluated” remains unknown, not a defect.

Consumer evidence remains qualified. The v12.0 phase review records Choplifter
and Ninja Golf reports from one older owner onboarding session, not independent
users; runner and C-host jobs are inferred from the shipped interfaces and
existing research rather than validated adoption. See the [phase research](../../milestones/v12.0-phases/30-user-jobs-and-player-runner-first-use/30-RESEARCH.md).

The [consumer review from 2026-11-11](CONSUMERS.md) is retained as a historical
snapshot. Its YM2151 proposal was adopted and shipped in v6.0; its sibling
checkout details are date-bound and must be rechecked before reuse. No current
Muhtari API, package or browser-host gap is established by that snapshot.

Read-only inspection of LibFuturo at commit
`cef893e39ad5e4c5aa9b09bf37059b12bf1f2883` found a dirty checkout and a
browser-host v2.2 stop at its one Firefox trusted-input attempt. A local
harness-ordering correction passed regression checks, but the browser was not
retried; its requirements remain unqualified. A Nov 19 sibling review selects
independent LibFuturo work, preserving that project's ownership. No Muhtari
host, ABI or portability need follows from the sibling stop. See the current
[sibling state](../../../../libfuturo/.planning/workstreams/browser-host/STATE.md)
and [sibling next-outcome review](../../../../libfuturo/.planning/notes/next-independent-work-review-2026-11-19.md).

## Owner-reported gameplay experience

On 2026-11-20 the owner said they have been using Muhtari to play commercial
games without issue. This is direct, firsthand evidence for the owner's current
use. No title list, host version, configuration or session record was supplied,
so it does not establish exact compatibility, other users' experience, or a
general commercial-game claim. It lowers the urgency of a generic gameplay
replay milestone.

On 2026-12-10 the owner ran a short smoke test of stable v0.18.1 on a Steam Deck
through ES-DE and RetroArch. Asteroids (USA) played without observed issues, and
Ninja Golf (Europe) reopened with a live RetroArch log confirming Muhtari loaded
it. These were brief checks with no captured session, save state or hash record,
so they are owner-confirmed for these two titles only — not a ledger pass, not a
broad compatibility claim, and not a substitute for a bounded replay with an
independent oracle. They reinforce the current judgment that a generic
gameplay-replay milestone is not urgent.

The 201 unevaluated ledger entries remain unknown, not reported failures. A
finite replay is still a useful long-term quality improvement if a named title
or scenario needs repeatable acceptance. It should require an exact lawful
fixture, region and device profile, bounded movie input, an independent expected
in-game state or event, and pass/fault controls. An emulator recording alone
is not an independent oracle. If those inputs cannot be established, keep the
scope at NO-GO. If owner-host or real-hardware evidence becomes necessary, stop
for separate authority.

## Other long-term candidate — bounded Windows ARM64 CI profiling

The v12.0 delivery review found zero queue delay at one-second precision and no
failed or cancelled jobs across the corrected-source and delivery runs. On the
current-main CI run, Windows ARM64 spent 16m50s in candidate build/test/package
and 26m52s in independent-base evidence; the Release run spent 15m30s and
25m18s in those same stages. The repeated 25–27 minute comparison is a measured
cost center, but no per-test attribution identifies a safe way to reduce it.
See the [v12.0 efficiency review](../../milestones/v12.0-MILESTONE-AUDIT.md#hosted-delivery-and-efficiency-review)
and [maintainer preflight](../../../docs/maintaining.md#local-github-actions-preflight).

A profiling-only milestone could identify an attributable substep and close
with no workflow change if evidence is insufficient. The owner describes this
as good long-term work, not an urgent need. Promote it if the measured wait is
materially slowing iteration. Preserve current and independent-base test
inventories, fault controls, source identity, release checks and installation
coverage. Do not assume that parallelism, caching, timeout changes or reduced
coverage are safe.

## Other roadmap areas

- **Source-qualified accuracy and hardware:** address a specific reproducible
  title-blocking correction or hardware profile when lawful independent evidence
  exists. Do not start a measurement-only phase. GameDrive remains NO-GO because
  its full timing/framing contract, lawful PCM oracle and resource bounds are
  incomplete; BupChip remains deferred without a source-qualified command and
  music format.
- **Tools and automation:** the headless trace and movie support already cover
  useful slices. Broader tracing, Python/AI environments, Lua, BK2/TAS and
  speedrun tools need demonstrated users or a concrete workflow gap.
- **Ports and player hosts:** handheld work needs measured time/power budgets.
  Browser and player UI work belongs to LibFuturo/Playstead, not a new Muhtari
  host or deliverable.
- **Legacy host integration:** nine v3.0 requirements remain deferred. Their
  host/device proofs retain their original authority stops; this roadmap does
  not reopen them.

The v12.0 audit also has three small non-blocking follow-ups: compare packaged
`.info` metadata with generated metadata, capture the libretro 2600 refusal
log, and document how to obtain the source tag matching the C quickstart. One
pre-existing Phase 30 whitespace record remains. Treat these as targeted
maintenance when relevant files are touched, not a separate feature milestone.

## Recommendation — improve CI turnaround first

The owner prioritizes reducing CI feedback time, with Windows ARM64 as the first
target. Recommend that as the next milestone: measure the critical path, then
make a safe, evidence-backed reduction while preserving every required quality
and release gate. The owner wants a finite gameplay replay as a follow-up, and
is open to an attractive homebrew game if fixture and footage rights can be
established. No specific title is selected yet.

Code readability and broader software quality should improve continuously.
Periodically inspect the full quality surface, rank concrete findings, and
address them in bounded slices; do not turn “make it beautiful” into one
unreviewable mass rewrite. A future brand/visual showcase can follow when its
purpose, lawful media and ongoing upkeep are clear. Keep the README as the short
entry point and let the website showcase the project and link into the docs
rather than duplicating them.

## Homebrew candidates and media rights

The owner is open to a high-quality homebrew as the lawful replay fixture and
visual showcase. The [candidate review](../homebrew-showcase-candidates-2026-11-20.md)
compares Dragon's Havoc, Cartesian Chaos, BOMB MAN 7800 and Rikki & Vikki.
Dragon's Havoc is the strongest visual candidate so far: its free demo has
scrolling scenes and boss variety, and it won the community-voted Atari 7800
Best Homebrew (Original) category for 2022 games at the February 2023 awards.
Cartesian Chaos placed second and has a free build; BOMB MAN 7800 is another
free build with bot matches that may suit repeatable play. These are candidate
leads, not a fixture selection. Free download is not permission to redistribute
the ROM, and none of the reviewed titles has a found license for Muhtari's
public game imagery.

For U.S. showcase planning, treat commercial game footage as copyrighted media:
copyright includes reproduction and public display, including images from
audiovisual works. Fair use is fact-specific, not a safe duration rule; seeing
similar clips on YouTube does not establish permission for this project. A
publisher's explicit media policy or written permission is the dependable path
for promotional GIFs. GIFs do not carry game audio, but any video or soundtrack
used elsewhere needs its own rights check. This is general planning information,
not a legal determination. See the [U.S. Copyright Office overview](https://www.copyright.gov/what-is-copyright/?c_id=11099&p_id=103)
and [Fair Use Index](https://www.copyright.gov/fair-use/?LanguageId=1).

Keep ROM rights and gameplay-capture rights as separate checks. A fixture added
to the repository also has to meet Muhtari's [asset policy](../../../ASSET_POLICY.md)
and manifest rules. No candidate ROM was downloaded or run during this research.

## Decision comparison

| Candidate | Value | Main risk | Minimum promotion evidence |
|---|---|---|---|
| Windows ARM64 CI turnaround (recommended next) | Reduce the measured critical path and improve developer iteration time. | The independent-base step may have no safe reducible work. | Stage/case attribution and a measured improvement preserving current/base/release coverage; otherwise a documented no-change result. |
| Finite gameplay replay (next) | Add one player-visible, repeatable in-game outcome using existing runner/movie behavior. | Fixture or footage rights and an independent oracle may not be available. | Exact fixture and permissions; region/device/input; independent expected outcome; pass and fault controls. |
| Code craft kaizen (ongoing) | Keep the whole product readable, understandable, correct and maintainable as it grows. | Subjective rewrites can churn stable code without measurable benefit. | Use existing ENGINEERING §§10–12; prioritize concrete defects/change burden and fix bounded slices with existing tests. |
| Brand, visual media and companion website (future) | Help visitors understand, trust and explore Muhtari, and connect to releases and technical proof. | Content rights, upkeep and purpose could remain unclear; stars/traffic are not guaranteed. | Owner brand assets; a purpose distinct from docs; rights for each game/clip; upkeep plan and useful evaluation signals. |

## Lessons applied

The v12.0 lessons say to run cheap, source-specific consistency checks before
long suites, distinguish stale generated metadata from clean-checkout behavior,
and avoid changing deadlines or workflow structure from one host's timeout or
from elapsed time alone. The profiling alternative therefore starts with
source-bound stage attribution and preserves every current/base/release gate;
it does not presume a workflow edit. See [project lessons](../../LESSONS.md).

## Evidence and confidence

| Finding | Evidence class / confidence | Source |
|---|---|---|
| v12.0 first-use work is shipped in v0.18.1; exact-source CI, Release and latest-install checks passed. | Direct release and CI receipts; high | [v12.0 audit](../../milestones/v12.0-MILESTONE-AUDIT.md), [project status](../../../docs/status.md) |
| The three supported entry routes are documented, and the runner already replays bounded input movies. | Current user docs and implementation contract; high | [README](../../../README.md), [runner guide](../../../docs/runner.md), [embedding quickstart](../../../docs/embedding-quickstart.md) |
| The pinned title list has no verified pass; untested rows do not identify defects. | Generated compatibility ledger; high | [compatibility ledger](../../../docs/compatibility.md) |
| Player evidence is limited to two reports from one older onboarding session; runner and C-host demand are inferred. | Dated evidence review; high for these limits, low for broad adoption | [v12.0 phase research](../../milestones/v12.0-phases/30-user-jobs-and-player-runner-first-use/30-RESEARCH.md) |
| The owner reports personal commercial-gameplay use without issue; the titles and setup are unspecified. | Direct owner report; high for the owner's experience, low for general compatibility | This review, 2026-11-20 |
| Owner smoke-tested stable v0.18.1 on a Steam Deck (ES-DE + RetroArch): Asteroids (USA) and Ninja Golf (Europe) ran without observed issues. | Direct owner report; high for these two titles, low for breadth (no captured session) | This review, 2026-12-10 |
| No exact lawful fixture paired with an independent gameplay oracle is recorded for the proposed scenario. | Current planning evidence review; medium-high for absence from project records, not proof that no external fixture exists | [2026-11-19 successor review](2026-11-19-successor-review.md), [compatibility ledger](../../../docs/compatibility.md) |
| Windows ARM64 independent-base comparison is a repeatable 25–27 minute cost center, with no safe optimization identified. | Direct v12.0 run receipts; high for measured duration, low for an optimization hypothesis | [v12.0 efficiency review](../../milestones/v12.0-MILESTONE-AUDIT.md#hosted-delivery-and-efficiency-review) |
| No new Muhtari API/package/browser need is established by the current evidence. | Inference from shipped first-use work and current, dirty sibling checkout; medium | [v12.0 audit](../../milestones/v12.0-MILESTONE-AUDIT.md), [sibling state](../../../../libfuturo/.planning/workstreams/browser-host/STATE.md) |

Do not reopen the nine deferred v3.0 requirements, denied Phase 12 request,
spent Phase 14 host scope, GameDrive NO-GO, or sibling-owned browser/player work
through this recommendation. Preserve their existing evidence and authority
boundaries. The owner has expressed priorities, but exact v13.0 requirements
and phases have not been written.
