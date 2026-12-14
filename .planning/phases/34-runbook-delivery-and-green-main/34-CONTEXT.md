# Phase 34 runbook and delivery

<domain>
Make the maintainer workflow reproducible. Deliver the measured no-change
result through the normal PR, exact-source main CI, Release evaluation and latest
install. Archive only after publication evidence is verified.
</domain>

<decisions>
- D-01. Put the repeatable method and current observation in maintaining.md.
  Keep per-run data and attributable conclusions in the planning evidence.
- D-02. Use the repository’s docs-only title policy. Track main CI and Release
  on the merged source, and independently verify the latest existing package,
  its original stable Release run and the latest-install command. Accept
  CID-02 only after those outcomes exist.
- D-03. Preserve unrelated existing stops and the dependency update on main.
</decisions>
