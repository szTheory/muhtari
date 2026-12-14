# Phase 32 measured CI critical-path attribution

<domain>
Measure existing successful Windows ARM64 CI and exact-source Release receipts.
Record a reproducible baseline and the strongest supported attribution. Workflow
changes, new hosted dispatches and new performance claims belong outside this phase.
</domain>

<decisions>
- D-01. Compare successful full push CI with other full push CI. Keep stable-release
  runs, PR runs, skipped jobs and cancelled attempts visible in their own cohorts.
- D-02. Use hosted job and step timestamps plus current/base quality artifacts.
  Verify build and baseline identities from the artifacts. Use timestamped logs
  for stage and case timing where available.
- D-03. Measure run creation to CI required success and stable publication/latest
  install separately. Track the Windows ARM64 job and its two major steps as
  diagnostic measures. Reconstruct the dependency path from workflow needs.
</decisions>
