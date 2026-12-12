# EXP01 — Proposed Diagnostic and Controlled Validation Protocol

Status: proposed; no new run performed. All work must occur in a separate revision workspace, never the historical simulation directory. Preserve archived inputs and external dependencies. Record tool versions, executable/library hashes, build and run commands and effective configuration. Confirm SUMO availability and inspect the external FLoRa patch before running end-to-end tests.

## Phase B — Diagnostic instrumentation

- Add an optional diagnostic trace (disabled by default) without changing selection logic, RNG draws, message scheduling, feedback or parameters. Use existing identifiers and add diagnostic correlation only if it can be done without changing semantics; document limitations.
- Record run/config/seed, ACM identity and lifetime, simulation time, message/decision index, traffic class, effective learning/window/exploration parameters, counters before/after, selected interfaces and actual reason, requested copies, observed feedback and termination. Do not conflate interface requests with PHY transmissions.
- Verify original source remains in v1.0.0; use a revision-only diff review and compare diagnostic-on versus diagnostic-off outputs under identical seeds. Never fabricate missing event identities or results.

## Phases C–D — Controlled tests

1. Candidate historical configuration: ADAPTIVE, window=10, learning=10, exploration=10, nominal scenario, seeds 0–9. The current source with overrides is not automatically equivalent to the historical executable. Compare with recovered per-run values and report differences.
2. Published-default configuration: ADAPTIVE, window=20, learning=20, exploration=10; otherwise matched. Keep results separate; record effective parameters.
3. Controlled accounting tests: generated decision counts 10, 20, 30, 60, 100; positive learning limits 1, 5, 10, 20, 40; exploration period 10. Hold observation window fixed for learning-only contrasts. Zero learning limit is a negative test under existing code (expected rejection), not a supported setting. Establish a controlled generation mechanism before asserting exact counts; do not silently infer them from run duration.
4. Check per-ACM learning count = min(G,L), periodic exploration count = floor(max(0,G-L)/E), and Dual count >= sum of mandatory learning and exploration for the inspected rule. Count actual fallback separately. Check selected counts, per-interface requests and termination/censoring. Record any missing observations or lifecycle resets.
5. Keep PHY timing and feedback validation as EXP02/EXP03 dependencies; do not use unvalidated latency as proof of QoS. Distinguish ADAPTIVE from UTILITY_ADAPTIVE in every configuration and figure.

## Acceptance criteria

- Effective parameters and exact run IDs recorded; results are stored in fresh paths with provenance.
- Decision reasons, learning/exploration counters and interface requests reconcile for every ACM and run; mismatches are logged, not suppressed.
- Diagnostic-on/off comparisons support absence of semantic changes, or differences are investigated.
- Historical reproduction status reported per metric (match, mismatch, not assessed); exact binary provenance remains unknown unless independently verified.
- All negative tests and limitations documented. No retrospective alteration of original evidence.
