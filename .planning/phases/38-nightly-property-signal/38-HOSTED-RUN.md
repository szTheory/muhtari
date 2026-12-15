# Phase 38 hosted measuring run

Dispatched once from the milestone branch. The whole run, including the `report` job, concluded success.

- run_url: https://github.com/szTheory/muhtari/actions/runs/49471579094
- run_id: 49471579094
- seed: 49471579094
- head_sha: 410e9d7a28a23661670cf7f168fcf1beab332226
- prop_conclusion: success
- job_wall_seconds: 1133
- slowest_seconds: 942.44
- runner: ubuntu-26.04, four workers, 10,000 cases per property

| test | seconds |
|------|---------|
| prop.state_continuation | 151.14 |
| prop.state_refusal | 153.94 |
| prop.split_run | 380.15 |
| prop.peek_pure | 454.68 |
| prop.input_at_vblank | 480.25 |
| prop.battery_observers | 313.97 |
| prop.battery_lifecycle | 651.79 |
| prop.instances_isolated | 942.44 |

Job wall is the job's started-to-completed time (05:30:50Z to 05:49:43Z). Every step passed, including "Every test ran". The `report` job ran and found no open Nightly issue.
Calibration, from the plan's formulas: scale = ceil(2 x 942.44 / 39) = 49; cap = ceil(2 x 1133 / 60) = 38 minutes.
One run is not a cohort: both bounds stay provisional.
