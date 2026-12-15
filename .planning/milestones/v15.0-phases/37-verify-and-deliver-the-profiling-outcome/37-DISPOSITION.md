# Publisher profiling decision

Keep the existing publisher checks and scheduling. In two matching Windows
ARM64 runs, the lifecycle and attestation groups accounted for about 93% of
the test. Setup took less than one quarter second. The whole test varied by
43 s even with equivalent publisher code and matching runner image, compiler,
inputs and test inventories. See the [Phase 36 profile](../36-attribute-publisher-control-time/36-PROFILE.md).

Optimizing setup or the static workflow checks would target very little of
the observed cost. The expensive groups cover independent API responses,
status and identity branches, and the order of release verification and
mutation. Combining them or replacing the shell boundary with in-process
mocks would change the behavior under test, and the grouped timings alone
cannot establish savings for any one call. No candidate reduction has
comparable before/after evidence.

Revisit when a specific repeated expense inside the lifecycle or attestation
group is isolated and removable while keeping the same exercised commands,
identities and verdicts. Verify with repeated matched Windows ARM64 samples,
the original fault inventory, the normal and independent-base test
inventories, and the normal release gates.

The only harness change is elapsed-time recording. The publisher, required
inventories, release equality, attestations and latest-install check still
run through their existing paths. The [maintainer guide](../../../../docs/maintaining.md#profiling-publisher-controls)
documents the local and hosted reproduction.
