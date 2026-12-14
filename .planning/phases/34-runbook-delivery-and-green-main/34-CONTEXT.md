# Phase 34 runbook and delivery

<domain>
Make the maintainer workflow reproducible. Deliver the measured no-change
result through the normal PR, exact-source main CI, stable Release and latest
install. Archive only after publication evidence is verified.
</domain>

<decisions>
- D-01. Put the repeatable method and current observation in maintaining.md.
  Keep per-run data and attributable conclusions in the planning evidence.
- D-02. Use the normal patch release path established in v12.0. Track the
  candidate and release commit separately. Accept CID-02 only after exact
  hosted outcomes exist.
- D-03. Preserve unrelated existing stops and the dependency update on main.
</decisions>
