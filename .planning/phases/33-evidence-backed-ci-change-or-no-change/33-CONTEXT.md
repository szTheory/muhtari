# Phase 33 evidence-backed CI decision

<domain>
Use the source-bound baseline to select a workflow change only if the same
fault and release coverage can be demonstrated with repeated comparable runs.
A documented no-change disposition is an accepted phase result.
</domain>

<decisions>
- D-01. Investigate the measured publisher harness before considering
  topology, timeout, cache or lane changes.
- D-02. Keep the measurement boundary. A CTest total can identify the cost
  center; individual equivalent shortcuts still need attribution and controls.
- D-03. Qualify useful local preflight and keep it separate from hosted results.
</decisions>
