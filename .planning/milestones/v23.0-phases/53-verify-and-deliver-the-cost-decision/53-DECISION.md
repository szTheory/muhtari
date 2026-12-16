# Decision on Windows ARM64 independent-base cost

Retain the independent-base comparison and its publisher fault controls.
In two direct main jobs with matching Windows ARM64 image, compiler, region
and fixture signatures, rehearsal lifecycle and attestation accounted for
about 49% of the entire comparison. Running serial base CTest dominates the
step. Candidate timing, release-test time and macOS start delays measure
different work. [Source receipts and reproduction](../52-tune-up-and-attribute-independent-base-cost/52-ATTRIBUTION.md)

The rehearsal lifecycle cases exercise successful completion, faults and
forbidden follow-up calls through the actual publisher entry point.
Attestation exercises signer/ref and version checks, tampering, rejection
of corrupted inputs, and whether failure prevents publication. Removing
cases or replacing the shell path with mocks has no demonstrated
equivalence. Changing independent-base scheduling would affect existing
workload and comparability. No comparable series identifies savings for
either proposal.

The next measurement that could change the decision is per-case time within
one leading group, tied to a concrete shared operation. If a narrow change
then has a credible equivalence case, compare repeated before/after runs for
the same role and align image, compiler, tools, fixtures, source and test
selections. Require a reduction in the changed group and whole publisher
case beyond the observed before range. Verify the same current/base source
binding, both normal and release inventories, all artifact checks and
representative fault rejections at the real script boundary. Review
required CI and Release completion separately for end-to-end effects.

Local `cmake --workflow --preset ci` exited 0 in a short disposable checkout
at the milestone's opening source. Normal and release JUnit inventory
checks and the documentation budget check each exited 0. The first
configure attempts in a clean archive stopped on absent pinned test inputs.
The successful checkout used the existing pinned inputs and kept its
outputs in scratch. At review, the delivery diff contained planning records
and the existing AGENTS.md owner direction. Product, workflow and test
sources used for the local gate have identical Git blobs.
