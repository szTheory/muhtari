# Quality evidence

Controller operating cost is observed with the existing frame, allocator,
property, fuzz and movie-owner seams. Compare neutral and ordinary input with
four-axis saturated motion, gun sampling with/without caller video rows, and
repeated keypad row changes on the same compiler, fixture and configuration.
Keep exact iterations, emulated ticks, observed events and host cost in execution
evidence; these observations do not create another speed threshold.

Motion clamps each submitted delta and accumulated residual to ±255 before
arithmetic. At minimum 454-tick spacing, 255 fresh steps drain in 115770 ticks.
A 119402-tick full NTSC frame admits at most 263 transitions per axis, 1052 over
four axes. Keypad closure visits a seven-node network for at most seven passes.
These finite policies bound hostile host work, independently of CPU polling;
the pin/timing tests retain their independent hardware-model expectations.
Movie 2 validates at most 33554432 immutable bytes before execution and retains
one cursor/packet, with no frame array. The existing file reader may allocate
one extra byte for over-limit detection; report that allocation honestly rather
than equating content bytes with buffer capacity. Late-invalid validation is
measured on the same maximum file as valid validation.

Ports retain device state and bounded deadlines; bus.c owns elapsed time and
chronological delivery, MARIA owns emitted light, and RIOT/TIA own their latches.
Generated replay extends those owners without a new abstraction or dependency.
Architecture review follows preparation/ENGINEERING §11: ownership, coupling,
control flow, independent tests and recurring cost, within the existing finite
review/gap rounds. The armed test-card +1% instruction guard measures that
workload only; it does not establish a controller-workload speed limit.

PAL retains the existing instance, bus, MARIA, synthesizer and port owners.
Selected timing is committed only after load validation; hosts query that selection
for storage and presentation. No new dispatch layer, dependency or per-frame
allocation is needed. Fixed quotient/remainder arithmetic handles long audio epochs;
streaming exhaustive bounds avoid denominator-sized tables. Independent literal
edges, mailbox numbers, coefficient arithmetic and real host outputs constrain
different failure mechanisms. Complete proof/diagnostic and policy workloads must
be measured together before timeout changes; optional tooling becomes a seed.
Review allows at most two fix rounds and one gap round. Existing required contract
defects remain blocking wherever found; another gap needs new evidence.

The PAL handoff at 140016, optical D64/W30/L9/T8 and paddle charge fit are selected
compatibility policies. The retained 85:342 analog mix is explicitly unverified
for production PAL hardware. A preliminary revision-2 schematic suggests 25:38,
with unresolved production applicability; it changes neither clock nor mix.
EEPROM's 5 ms remains a compatibility duration. Agent review judges docs against
source and actual frontend output; only identity-bound consent or execution on
the owner's hardware requires owner action.

The root `quality.json` owns ordinary integer floors, ceilings and bounded dated reasons.
Native, hygiene and ASan observations come from completed, inventory-checked JUnit;
archive sizes come from the three validated zip files. Native counts cover ABI,
fuzz replay and public compatibility title predicates, including their controls.
Zero findings require the actual ABI, fatal-warning, analyzer or sanitizer judge.
Each observation identifies its built SHA, configuration, producer and source run.

Each lane measures the built commit only. `quality.json` bounds are judged
against the base commit's stored policy, read from Git at the event base, so a
loosened bound needs a dated reason (below). Native floors apply to every native
leg. A metric the base policy lacks needs a bound equal to the measured value,
the lowest lane for a floor and the highest for a ceiling, and fails if it has
none. An unequal bound is refused as `quality: new metric`; a bound the value
already violates is refused first as `quality: measured regression`.

A new metric's bound is self-referential: it is compared only with the
candidate's own measurement. A new metric must therefore measure the same on
every lane. A pull request and a push to `main` measure a subset of lanes
(Linux only), while release, rehearsal and dispatch runs measure all of them. If
another platform measures worse than every Linux lane, no bound passes both:
the Linux value fails the full run as a measured regression, and the worse value
fails the Linux-only run as `quality: new metric`. A pull request that only runs
the Linux lanes can merge the Linux value and fail afterwards in a full run.

Archive bytes are required observations, without a numeric acceptance cutoff.
The historical compressed minimum did not establish a present platform capacity.
The separate 2026-10-24 purpose review retired that cutoff rather than choosing
another arbitrary number. Every native measurement remains typed and bound to
its source SHA, run and configuration. The join reports each lane and keeps the
peak in its output. Exactly three component ZIPs, expected members,
notices, prohibited-asset rules and release integrity remain required.
A future resource limit needs a named consumer objective and comparable evidence.

An exact reason names the metric, old/new bound, rationale, grant and expiry dates;
its lifetime is at most 60 days. Inherited expiry and renewal are checked every run.

Fixture comparison permits a narrow additive relation: only unique new rows for
`tests/diag/activision.a78`, `tests/diag/absolute.a78`,
`tests/diag/fractalus.a78`, `tests/diag/battery.a78`,
`tests/diag/controller-light.a78`, `tests/diag/controller-analog.a78` and
`tests/diag/controller-motion.a78`, `tests/diag/pal.a78` and
`tests/diag/bankset.a78` and `tests/diag/expansion.a78` may be added.
BankSet and expansion additionally require the exact
owned source pin and digest recorded in the admission function; a plausible
but forged pin or digest fails. Its source and config are committed before
the signed fixture, and the existing rebuild recipe checks those bytes.
Expansion pass/fault cases use its actual admitted row in producer
and join runs, including later bases that protect the addition as an old row.
Each has exactly six tab-separated fields:
the named path, `this-repo`, a nonempty pin without whitespace, `MIT`, a 64-digit
lowercase SHA-256 and `-`. All old rows and other manifest text remain byte-identical
and in order. Changed, deleted or duplicate old paths, duplicate additions,
unrelated paths, malformed fields and added comments fail. A later base containing
any named row protects it as an old row; that row cannot be edited or repeated.

The producer obtains trusted manifest bytes directly from the independently resolved
event-base Git commit, alongside the base-policy and SHA authority. PRs use
the event's base SHA, pushes use `before`, and dispatches and scheduled runs use
the first parent of the checked-out commit. A base equal to the built commit is
refused. After proving the relation, the observations record the trusted
manifest's SHA-256; no candidate-provided digest is accepted. Local production
without an event records the raw manifest digest and writes no base files, so
the join refuses it.

Each observation records compiler and platform as provenance; they are compared
with nothing. Built-sample expectations normally require raw byte equality.
The only annotation transitions permit exactly one complete
`# behaviour_revision 2` line to become `# behaviour_revision 3`, or exactly one
revision 3 line to become revision 4, or revision 4 to become revision 5,
or revision 6 to become revision 7, or revision 7 to become revision 8, or revision 8 to become revision 9, with
its newline and every other byte unchanged. Revision5-to-6 additionally
permits only the four exact colorfade/fontcheck/mousedemo/screensafe frame-chain
transitions attributed to the causal stretched-HALT fit. Reversing only that
clamp restores the old chains; all source, tool and ROM pins remain exact.
Missing or duplicate annotations, reverse or skipped transitions, another revision,
changed rows, tool/source pins, hashes, comments or trailing bytes fail. An unchanged
file retains ordinary raw equality; no general comment-stripping rule applies.

The producer obtains the complete original `tests/built/expected.txt` with
`git show` from the same event-base SHA. After proving raw equality or one of
those exact annotation transitions, it records the raw trusted file's SHA-256.
No caller-supplied path or digest can replace it; sample pins and contents are
not rewritten. Production without an event records the current raw sample
digest. These recorded digests do not admit fixture
bytes, validate licensing, prove a diagnostic's behavior or replace raw content
hashes. Manifest admission, exact fixture digests, the `diag.rebuild` check and hash
coverage retain their separate authority.
The battery, controller and PAL names are comparison permission only: admitting their
actual bytes and proving diagnostic behavior remain separate requirements. PAL
controls use a renamed owned manifest row until the actual PAL row is admitted,
then automatically exercise that row. Genuine temporary event-base Git commits
drive the producer and join; old-row edits, deletions and
reordering, repeated paths, unrelated names, malformed fields and forged trust
inputs must fail.
PAL join controls mutate copies of actual producer outputs: omitted
lanes/files, mixed SHAs, wrong runs, forged base SHA/policy and
missing/unavailable archive observations fail independently.
Failed ordinary/release inventories and a missing component ZIP produce no fresh
observation. Controlled eight-lane copies test the consumer; they establish no
hosted native execution or PAL numeric/hash acceptance.
Supporting the annotation
transition changes neither the live core revision nor its diagnostic report judge;
both must advance together when the implementation lands. Existing frame/audio
digests and source/tool pins remain protected.
The 4-to-5 permission prepares the shared TIA VBLANK D6 low-latch and D7 pot-dump
correction described by the [Atari input-port specification](https://www.blarworld.net/stella/8.%20Input%20ports.html).
It authorizes only that annotation comparison; hardware behavior, affected numeric
expectations and the production revision must land with their own tested change.

The maintenance-line metric and its exclusive counter, inventory and adoption
handling are retired. The trusted-base key-retention check permits only the literal
legacy `gate_lines` key to be absent from candidate policy. Raw base-policy bytes
remain unchanged and independently authenticated; every other base key must remain.
A newly introduced metric follows the equal-to-measured rule above. This
transition adds no generic ignored-key list or closed metric registry;
the current judge does not reject every additional observation key or complete
unknown metric. For changed check architecture and new resource bounds, follow
ENGINEERING §11 in the preparation index.

The required `quality` job downloads the exact six native, hygiene and ASan artifact
set from its own run. Linux-only runs (pull requests and pushes) have the Linux native lanes; full runs have six.
Every lane supplies its observations, the event-base SHA and the unchanged base
policy. Missing or extra files and lanes, wrong identities, or a base SHA or
policy that differs from the join's own Git read fail. Each observation is
checked before reducing to the worst measured value per bound and calling the
existing typed judge.
Direct PR runs additionally require the actual test-card Ir artifact.
Pushes and release-called CI report intentionally unexecuted Ir as unavailable.
Planning-only CI skips quality alongside the other heavy work; `CI required` checks
its exact dependency membership and rejects failed, omitted or wrongly skipped quality.

Coverage, open crashes, backlog and comparable historical duration remain explicit
gaps. Library, WASM and property observations remain advisory. Cachegrind evidence
names the test-card workload and retains the existing semantic comparator; its
test-card threshold is armed after the [arming controls](testing.md#performance);
the broader workload remains limited to that fixture.
An absent or unstable base is unavailable, not a passing comparable measurement.
Hash equality, public compatibility, ABI, sanitizers, performance and archive
semantics retain their independent consumers. The aggregate owns ordinary thresholds
and reasons, without replacing those domain judges or promoting advisory lanes.

The existing frame/audio artifact also carries the owned Activision, Absolute and
Fractalus diagnostics. Each must identify its board, complete the fixed numeric
mailbox and supply both requested frame hashes plus every raw-audio/PCM field.
The driver validates the mailbox identity, record count, CRC and expected values
before those rows enter equality. These diagnostics are silent; an empty raw
transition stream is expected, while PCM bytes and sample counts still agree.
The older test-card, soundtest and POKEY rows retain their byte meanings. The
performance workload remains the test card. Diagnostic success does not establish
untested retail gameplay or new physical hardware measurements. PAL execution has
its separate numeric and sustained-output predicate, not an inferred board claim.

Battery equality appends first/second frame, raw-audio, PCM, mailbox and save observations after the
numeric and all-byte media judges accept two fresh runner executions. The complete ordered 69-row
schema includes every retained observation and refuses matching omissions or duplicates. The five
retained behavior metadata rows advance from 3 to 4; all retained digest and numeric values remain
unchanged. Optional HSC firmware and battery-save claims have loaded-module tests plus the separate
two-launch RetroArch byte and pixel proof; neither implies save states, speech or firmware routines.

A local package check establishes only that lane's artifacts. Acceptance requires
a full run with all six native observations, release-content checks and the
authenticated join with exact event-base and head identities. The only retired metric keys that
may disappear from trusted bound policy are the former maintenance-line and archive
cutoffs; unrelated deletion or loosening still fails.

Top-level MSVC Release builds use `/O1 /Ob1`: minimum-size optimization with
expansion limited to explicitly inline helpers. Embedded builds keep the consumer's
options. The same objects run the tests and enter the three component archives.

The Windows HSC loader probes disk-file type through Kernel32 and closes the
probe before reading firmware; it does not request unused CRT time metadata.

Controller acceptance keeps early attributed package measurements and final
six-native checks. Record library, runner and libretro ZIP sizes and sums for
the exact candidate, with its full SHA, compiler/platform, runner image and run
URL; inspect producer JSON and consume it through the authenticated join. When a
comparison is needed, use the lane report in the `quality` job log of an earlier
run on `main`; only a full run reports all six lanes. A dispatch alone is not
acceptance.
Investigate unexpected growth against the changed payload and consumer need;
a historical compressed minimum alone is not a capacity requirement.
Attribute compressed code, headers/notices and container overhead when useful.
Size optimizations retain the API, fixture corpus and native/performance checks.
Intermediate device slices record local full-workflow package measurements; final
phase acceptance owns the full exact-source native matrix. Run an earlier hosted
probe when a concrete platform/integration uncertainty warrants it.

## No longer checked

CI no longer builds the base commit for quality observations. That drops:

- a separate measurement of a new metric's starting value;
- proof that the base commit still builds and tests (only the `perf` job builds
  the base runner, on direct pull request runs; pushes, dispatches, scheduled
  runs and release calls build no base);
- a comparison of compiler or platform between base and candidate;
- base archive sizes and a base ZIP comparison;
- a base inventory and test pass on the same runner image.

Performance keeps its comparator and `tests/perf/allow.txt`; compatibility keeps its
ledger judge and `tests/compat/allow.txt`. Each store matches the domain identity and
checks a reviewed expiry within 60 days. Compatibility always requires fresh results
to equal evaluated ledger rows by identity, status and evidence in both directions,
even with an allowance. A live matching allowance can waive loss of a trusted-base
pass. Once merged, that nonpass can become the next base without the original pass
obligation. These legacy stores provide no immutable grants, renewal prevention or
automatic restoration. Their policy remains separate from ordinary aggregate reasons.
