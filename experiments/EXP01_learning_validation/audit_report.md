# EXP01 — Phase A: Original Implementation Audit

**Project:** AH-V2X | **Manuscript:** COMNET-D-26-06936  
**Date:** 2026-12-12  
**Status:** Historical and static audit complete within recovered evidence; executable provenance and runtime validation remain open.  
**Baseline:** v1.0.0 (b7dfc26), revision HEAD 169b14a (user-provided Git comparison: only README.md and CITATION.cff differ).

## 1. Executive conclusion

The nominal campaign's effective learning limit and observation window were both 10, not the published source defaults of 20. All ten recovered scalar files record ADAPTIVE, exploration period 10, and seed sets 0–9. Every numeric field in the corresponding repository CSV rows matches the recovered ACM scalar data (relative tolerance 1e-12, absolute tolerance 1e-15). The discrepancy raised by Reviewer 3 is therefore explained at the configuration and aggregate-accounting level. Exact historical executable identity, individual decision reasons and experimental reproducibility are not established. No simulation was run and no original source or result was changed.

## 2. Evidence and chain of custody

- `nominal_historical_evidence.tar.gz`: 10 scalar files, 10 older logs, 3 current source/configuration files; SHA-256 matches the checksum supplied at acquisition.
- `historical_source_snapshots.tar.gz`: 66 source/configuration members (see inventory for actual count and individual digests).
- `AH-V2X-EXP01-source.zip`: revision source and archived summaries. The three current files in both historical archives and the ZIP are byte-identical (ACM C++, NED, INI).
- `evidence_sha256.txt`: archive-level checksums; `historical_snapshot_inventory.csv`: member-level checksums, timestamps and selected source markers; `nominal_runtime_validation.csv`: per-run scalar/log identities, effective parameters and accounting checks.
- User-supplied Git/WSL terminal evidence: Ubuntu 24.04.4 LTS, WSL2, directories for OMNeT++ 6.1.0, INET 4.5.4, Veins 5.3.1, FLoRa 1.2.0. Working simulator and SUMO availability are not yet established. LoRa feedback producer located by user terminal grep in FLoRa `src/LoRa/NetworkServerApp.cc:335`, but its contents were not supplied in these archives.

The archive files are read-only inputs for this audit. Preserve them outside the Git working tree and do not overwrite existing raw files. The ten log run IDs differ from the ten scalar run IDs; do not pair them as records of the same execution. Run-ID timestamps have no recorded timezone here, whereas tar mtimes are Unix timestamps; the displayed clock times differ by approximately three hours for the scalar outputs. Do not infer exact source/run ordering from unnormalized clocks. File timestamps and backup names are supporting evidence, not proof of executable provenance.

## 3. Historical source comparison

| Evidence file (line numbers) | Verified content |
|---|---|
| `AdaptiveCommunicationManager.cc.STABLE-ENVELOPE:44,47` and `AdaptiveCommunicationManager.ned.STABLE-ENVELOPE:12` | Learning 10 and exploration 10 in C++; NED observation default 10. |
| `AdaptiveCommunicationManager.cc.before-unbiased-selection:535–562,577–628` | Mandatory learning; exploration every tenth post-learning decision; fixed 11p preference whenever 11p is feasible; LoRa otherwise if feasible; Dual fallback. |
| `AdaptiveCommunicationManager.cc.before-acm-parameters:591–668` | When both radios are feasible, select lower last observed delay; otherwise sole feasible radio or Dual fallback. |
| `AdaptiveCommunicationManager.ned.before-acm-parameters:12` | Window default 10; learning and exploration not exposed as NED parameters. |
| `AdaptiveCommunicationManager.ned.bak_before_reviewer_fix:12–14`; `AdaptiveCommunicationManager.cc.bak_before_reviewer_fix:64,93,177–193` | Configurable window, learning and exploration; all default 10. C++ reads parameters and validates positive values. |
| `AdaptiveCommunicationManager.cc.bak_before_reviewer_fix:815–829,863–877` vs `AdaptiveCommunicationManager.cc.bak_before_utility:815–828,866–879` | Reliability update changes from reception success to delivery within deadline. This is separate from changing the learning/window defaults. |
| `AdaptiveCommunicationManager.cc.bak_before_utility` vs `AdaptiveCommunicationManager.cc.bak_before_utility_counters:544–750,759–905` | First recovered C++ snapshot containing a distinct UTILITY_ADAPTIVE branch; ADAPTIVE remains distinct. |
| `AdaptiveCommunicationManager.ned.bak_before_utility:12–25` | Window and learning defaults 20; exploration 10; reliability/latency/cost weights 0.5/0.3/0.2; radio costs both 0.5. |
| `AdaptiveCommunicationManager.ned:20–33`; `AdaptiveCommunicationManager.cc:279–295` | Published defaults 20/20/10; initializer 10 is overridden at initialization. |

The recovered files establish that the NED defaults changed between the 10/10/10 and 20/20/10 snapshots. They do not establish the exact edit time or the binary used by the nominal run. The recovered scalar parameters demonstrate that the historical runtime exposed configurable learning and exploration; snapshots lacking these parameters cannot be assumed to reproduce the exact historical configuration. Candidate reconstruction: parameterized ADAPTIVE with explicit 10/10/10, tested against the archived outputs. Do not designate a candidate as the original executable without independent evidence.

## 4. Nominal accounting verification

All ten `.sca` files record `observationWindow=10`, `learningDecisionLimit=10`, `explorationPeriod=10`, `strategyMode=ADAPTIVE`, `spreadingFactor=7` and `payloadBytes=50`. Each seedset is distinct (0–9); this does not establish independence of all random sources, including SUMO.

| Metric | Total | Mean |
|---|---:|---:|
| Generated | 299 | 29.90 |
| 11p only | 180 | 18.00 |
| LoRa only | 0 | 0.00 |
| Dual | 119 | 11.90 |
| 11p requests | 299 | 29.90 |
| LoRa requests | 119 | 11.90 |
| Total interface requests | 418 | 41.80 |
| Archived Static Hybrid requests (CSV) | 598 | 59.80 |

All ten runs satisfy G = S11p + SLoRa + D, T11p = S11p + D, TLoRa = SLoRa + D. Under the inspected learning/exploration rules, one continuously active ACM and complete accounting, D_min = min(G,L) + floor(max(0,G-L)/E). For L=10 and E=10, nine runs with G=30 have D_min=12; run 6 with G=29 has D_min=11. Observed counts equal this bound for all runs. The exact sequence is not observed. Historical request reduction is 1−418/598 = 30.1003%. For L=20 and E=10 with the same G, the conditional minimum is 508 requests (50.8/run), giving maximum reduction 15.0502%. These are request-level bounds, not PHY measurements or new simulation outcomes.

## 5. Finding register and disposition

| ID | Status | Finding / disposition |
|---|---|---|
| AF01 | CONFIRMED | Historical 10/10 parameters versus published defaults 20/20 (all ten nominal runs). |
| AF02 | CONFIRMED | Aggregate accounting and all archived numeric CSV fields match raw scalars. |
| AF03 | CONFIRMED | ADAPTIVE selected, not UTILITY_ADAPTIVE; do not attribute nominal outcomes to utility. |
| AF04 | CONFIRMED | Historical source evolves from priority selection to lower-delay selection; utility is a separate branch. Exact run implementation unknown. |
| AF05 | CONFIRMED | Distinct log/scalar IDs; log detail unavailable for matched scalar executions. |
| AF06 | CONFIRMED | Seed sets 0–9; full random-stream independence NOT ASSESSED. |
| AF07 | CONFIRMED | Source snapshots bracket default change from 10 to 20; exact edit time and binary provenance unresolved. |
| AF08 | CONFIRMED | sent11p/sentLoRa are request-level counters in current ACM (`simulation/AdaptiveCommunicationManager.cc:1238–1278`); PHY accounting NOT ASSESSED. EXP15. |
| AF09 | CONFIRMED | Equal abstract radio costs cancel in pairwise utility comparison (`simulation/AdaptiveCommunicationManager.ned:24–33`). EXP15. |
| AF10 | CONFIRMED | Sensitivity configurations vary window and learning together (`simulation/omnetpp.ini:803–816`). EXP14. |
| AF11 | NOT ASSESSED | Nominal SF7 and 50-byte application parameter recorded; actual PHY payload/airtime and delay semantics unresolved. EXP02. |
| AF12 | CONFIRMED / NOT ASSESSED | Local 11p feedback uses direct messaging; external LoRa producer location recovered but implementation and provenance unverified. EXP03, EXP16. |
| AF13 | CONFIRMED | Current single pending state and interface timeouts create possible overlap/deadline misclassification; runtime incidence not assessed. EXP03, EXP11. |
| AF14 | CONFIRMED | Current latest-delay estimator and optimistic initial reliability require validation. EXP05. |
| AF15 | NOT ASSESSED | Equal effective payloads, PHY counts, dynamic/mixed result reproducibility and exact SUMO version remain open. EXP02, EXP04, EXP15. |

## 6. Closure and next phase

Phase A is closed as a bounded static/historical audit, not a successful reproduction. Its principal configuration discrepancy is confirmed. Unresolved binary provenance must remain explicitly documented; if additional evidence is available, append rather than overwrite this report. Phase B must preserve all existing decision rules and add diagnostics in an isolated revision working tree. Phase C/D will verify controlled conditions; Phase E will address defects only after evidence; Phase F will reproduce the historical and manuscript configurations separately; Phase G will validate the conclusions. No numerical results should be replaced with theoretical values. See `protocol.md` for proposed controls and acceptance criteria.
