# Nightly `prop`: smallest route to a completing job (2026-12-15)

## Recommendation

1. **Measure (two numbers).** In `.github/workflows/nightly.yml`: `timeout-minutes: 9` -> `45` (line 187) and
   `-DMUHTARI_TIMEOUT_SCALE=10` -> `60` (line 200; 39 s x 60 = 2,340 s per test). Keep 10,000 cases, `-j 4`, one job.
   The comment must say `provisional` or name a run (`tests/cmake/timeouts.cmake:24`). Fix the stale comment
   (lines 172-178: "four" properties, 390 s) and `docs/testing.md:316`.
2. **Then calibrate (DEC.47)** from that run: scale = ceil(2 x slowest test / 39), cap = 2 x job wall in minutes.
3. **Then surface it:** add `prop` to `report.needs` (line 214) and drop `continue-on-error` (line 188).

Raising the cap alone cannot work: registered per-test timeouts already fire before the job cap.

## Facts

- `prop` was cancelled at 9 min in all 15 scheduled runs 2026-12-01..15 (also 11-20, run 44673831419), including
  runs whose overall conclusion is `failure` for another job (49212360257, 47478087769).
- Command: `ctest -L prop -j 4` (`nightly.yml:205`), 8 properties plus 2 `built.*` fixtures
  (`tests/prop/tests.cmake:23-49`). Each has base TIMEOUT 39 (`:31,39,48`; 75 is Windows only, `:25-29`),
  multiplied by the scale at `cmake/MuhtariTests.cmake:21`.
- Runner: `ubuntu-26.04`; public repo, so 4 vCPU ([GitHub docs](https://docs.github.com/en/actions/reference/runners/github-hosted-runners),
  `ENGINEERING.md` section 1 table). The `ci` preset is Release, no sanitizer (`CMakePresets.json`).

Seconds at 10,000 cases, from job logs of the 16 runs above:

| Property | Completed times | Outcome in the other runs |
|---|---|---|
| `state_continuation` | 120-245 | always passed |
| `state_refusal` | 120-235 | always passed |
| `split_run` | 295-383 | often timeout at 390 |
| `peek_pure` | 355-382 | usually timeout at 390 |
| `input_at_vblank` | 376-379 (3 runs) | timeout or cancelled |
| `instances_isolated` | never | timeout at 390 or cancelled |
| `battery_lifecycle` | never | cancelled by job cap |
| `battery_observers` | never | cancelled by job cap |

- Identical job shape, 2x spread (state properties). The seed is the run ID (`nightly.yml:204`), so host and
  workload both vary.
- **Silent failure, confirmed:** run 49462878335 has `prop` cancelled, and `report` logs
  `nightly: success (...)` over the other five jobs (`nightly.yml:214`), which closes any open nightly issue.

## Inferences (estimates, not measurements)

- From `ci.yml` run 49459054597 linux-x64 at 100 cases (isolated ~16 s, battery_lifecycle ~10 s, split ~6 s) and
  a local Release run at 1,000 cases (isolated 88 s, battery 71 s each, split 27 s; machine heavily loaded, so
  ratios only): `instances_isolated` ~800-1,600 s, battery properties ~500-1,000 s.
- Total test work ~3,600 s on a fast host, so wall ~20 min, ~35 min on a slow one. 45 min and 2,340 s leave
  margin; neither is derived to the DEC.47 2x rule, hence `provisional`.

## Options

| Option | Verdict |
|---|---|
| Raise cap and scale | **Take.** Two edits, existing JUnit check unchanged |
| Cap only | Fails: `split_run`, `peek_pure`, `isolated` still hit 390 s |
| Matrix per property | Not now. Wall stays bounded below by `isolated`; `check_junit.cmake -DLABELS=prop` (line 209) expects all eight in one file, so it needs new filtering |
| Higher `-j` | No. 4 vCPU already saturated; per-test times would lengthen (inference) |
| Fewer cases | Not before a complete cohort (SEED-010). Revisit only if wall time actually matters; public-repo minutes are free |
| `COST` to start long tests first | Optional later; may shave a few minutes, unmeasured |

## Report job

Yes, it should surface `prop`. `prop` has gone at least two weeks without a result while `report` said success.
The nightly is not a required check, so adding it blocks no merge; the cost is an open issue on a bad night.

- Do this in step 3, not step 1, to avoid a known-red issue while measuring.
- Removing `continue-on-error` as well: GitHub may report `needs.prop.result` as `success` for a failed
  `continue-on-error` job. **Not verified** (docs silent); removing it avoids the question.
- This amends the ten-successes rule (`nightly.yml:179-181`, `docs/testing.md:317`, SEED-010). Record it as a
  milestone decision. The stricter alternative keeps the rule and leaves failure visible only in the run list.

## Dispatch from a branch

- Yes. `nightly.yml` is on `main`, so `gh workflow run nightly.yml --ref <branch>` is accepted
  ([GitHub docs](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow)); it
  uses the branch's file (standard behaviour; that page does not state it). The branch must be pushed. `prop`
  runs because the event is not `pull_request` (line 185). The PR trigger skips it.
- Side effects: all jobs run, and `report` also runs (line 215), so a branch dispatch can open, comment on or
  close the real nightly issue.
- Dispatch is a remote action under AGENTS.md; nothing was dispatched here.

## What may trip

- `tests/policy/nightly.cmake:8-30` (`policy.nightly.controls`): requires a `prop:` block with every line indented
  4+ spaces containing `if: github.event_name != 'pull_request'`, and the 100-case default in `tests/prop.h`.
  Neither recommended edit touches these.
- `tests/cmake/timeouts.cmake`: the timeout comment rule above.
- No test found that pins the cap, the scale, `report.needs` or `continue-on-error`. Run the `ci` workflow preset
  to confirm (not run here).

## SEED-010

It says not to change the bound from censored receipts. Step 1 sets a deliberately loose measuring bound, not a
calibration from them, but it does change the bound: the v16.0 scope should say so explicitly. Acceptance for
step 1: all eight pass, `Every test ran` passes, and the eight times plus seed are recorded by run URL. One run
is not a cohort; keep the cap provisional until more samples exist.
