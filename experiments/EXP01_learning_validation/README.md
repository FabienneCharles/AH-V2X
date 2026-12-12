# EXP01: Learning Phase and Transmission Accounting Validation

Phase A evidence package, 2026-12-12. Proposed repository destination: `experiments/EXP01_learning_validation/`. Contains documentation and derived evidence only; no simulator source changes or new simulation results.

- `audit_report.md`: consolidated historical/static findings and limitations.
- `protocol.md`: proposed diagnostic and controlled validation plan.
- `nominal_runtime_validation.csv`: independently extracted scalar parameters and accounting checks, with source hashes and separate historical log IDs.
- `historical_snapshot_inventory.csv`: archive-member checksums, UTC mtimes and extracted source markers (blank = marker absent, not a zero value).
- `evidence_sha256.txt`: input archive checksums. Original archives are not included; preserve separately.

Status: Phase A completed within the available evidence; Phase B pending. Exact historical executable identity, full external dependency provenance and runtime validation remain unresolved. Do not overwrite or replace the original published results. Review before committing these files to the revision branch.


## Phase B validation update

2026-12-12: B01-B12 passed within the selected regression scope. Phase B documentation and evidence inventory are available in `phase_b_validation.md`, `phase_b_validation.csv` and `phase_b_evidence_sha256.txt`. Use `parse_diagnostics.py` for log extraction and `validate_phase_b_results.py` to recheck the saved regression matrix. This update supersedes the earlier Phase B pending status above. Git integration and subsequent EXP01 phases are not established by this documentation.
