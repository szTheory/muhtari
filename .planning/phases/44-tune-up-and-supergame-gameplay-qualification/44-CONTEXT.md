# Phase 44: Tune-up and SuperGame gameplay qualification - Context

**Gathered:** 2026-12-15
**Status:** Ready for planning

<domain>
## Phase Boundary

Qualify one observable input effect on the pinned NTSC SuperGame+RAM
sample and review current CI, Release and scheduled Nightly evidence.

</domain>

<decisions>
## Implementation Decisions

### Decided autonomously
- [Fixture] Q: "Which build route establishes identity and intended use?" → Selected: "Reuse built.doublebuffer and the existing build-only asset policy." — reuses an already pinned sample and leaves policy unchanged.
- [Observation] Q: "How should the action be compared?" → Selected: "Use a finite P1 directional hold and omission from fresh loads in a released ProSystem binary and Muhtari." — disposable experiments can be repeated before any test is added.
- [Delivery] Q: "How should the pending schedule affect qualification?" → Selected: "Review the scheduled run as it arrives and continue the independent replay work." — preserves the existing coverage and Nightly limits.

</decisions>

<code_context>
## Existing Code Insights

- The pinned samples use `tests/built/expected.txt` and `built.<name>`.
- Phase 42 demonstrates a headless libretro reference and runner movie pair.
- Phase 43 provides the existing native and Wasm regression pattern.

</code_context>

<specifics>
## Specific Ideas

Confirm a visible player sprite displacement with pre-action agreement
and repeatability. GO requires fixture-use evidence and an independent
action and omission result.

</specifics>

<deferred>
## Deferred Ideas

Track broader responsiveness, cheat and CI feedback work in the product roadmap.

</deferred>

## Approved fixture change — 2026-12-15

After the pinned demo's NO-GO, the owner approved one first-party
SuperGame+RAM scene. Keep the NTSC, bounded P1 action, independent
reference and fresh-load omission requirements.
