# EXP01 Phase B: Diagnostic instrumentation and behavioral regression

## Status and scope

B01-B12 passed within the defined implementation and paired regression scope on 2026-12-12. This report documents B13. B14 remains subject to human review and Git integration. Phase C and the subsequent scientific validation of EXP01 remain pending. The diagnostic work does not correct the historical learning configuration discrepancy or change the selection algorithm.

## Implementation

| Activity | Evidence |
|---|---|
| B01 | Inspection of original strategy branches and accounting |
| B02 | Optional NED parameter `exp01DiagnosticsEnabled`, default false |
| B03 | Effective runtime configuration record |
| B04 | One decision record at the common post-selection point |
| B05 | Actual branch reason and learning/adaptive counters |
| B06 | Application-level request counter deltas after dispatch |
| B07 | Feedback handling, timeout, pending overlap and normal finish records |
| B08 | External Python extraction into six CSV files and a manifest |
| B09 | Source hashes, marker inventory and preservation checks |
| B10 | Release build and linked dependency verification |
| B11 | Nominal ON/OFF smoke tests and regression against B03 |
| B12 | Eight paired cases, each with baseline, OFF and ON |

Source changes are limited to `simulation/AdaptiveCommunicationManager.cc`, `simulation/AdaptiveCommunicationManager.ned` and the new `parse_diagnostics.py` in this experiment directory. The decision index is the sum of the three selection counters and is local to each ACM instance. No packet-level identifier is asserted; `messageIdentifier=unavailable`. Feedback is labeled `correlation=UNVERIFIED` and describes the current ACM context, not a proven per-message match.

## Diagnostic records

| Marker | CSV | Meaning |
|---|---|---|
| EXP01_CONFIG | config.csv | Effective configuration, run and ACM identity |
| EXP01_DECISION | decision.csv | Selected interfaces, reason, class and phase counters |
| EXP01_TX | tx.csv | Selection flags, dispatch availability, counter deltas and match flag |
| EXP01_FEEDBACK | feedback.csv | Accepted/ignored feedback and applied/ignored timeout events |
| EXP01_PENDING | pending.csv | New generation while an earlier pending flag remains set |
| EXP01_TERMINATION | termination.csv | Counters and pending flags at normal finish() |

Records are emitted through EV_INFO only when diagnostics are enabled. The parser accepts one run per log, joins run metadata using ACM identity and refuses to overwrite an existing output directory. Empty fields denote absent source fields, not zero. Empty record types may contain only the common header fields. Parser extraction is separate from scientific validation. Request counters do not measure physical-layer transmissions or delivery.

## Regression design and environment

The uninstrumented baseline is Git commit `83862be277e65b77031205ac6c1c930abbf396b5`. Baseline and instrumented executables were built separately with matched dependencies in the recovered Nix 24.11 environment (OMNeT++ 6.1.0, INET 4.5.4, Veins 5.3.1, FLoRa 1.2.0, SUMO 1.21.0; Clang 18.1.8). The FLoRa installation contains project-specific feedback code; an unmodified upstream checkout is not asserted equivalent. Full dependency patch publication remains pending.

Each case used run number 0, the indicated OMNeT++ seed set, a 300 s simulation limit and non-express Cmdenv logging. SUMO launch configuration and seed were matched within each triplet. All observed SUMO seeds were 0, including the nominal OMNeT++ seed set 1 case. These are deterministic paired regression cases, not independent statistical replicates.

The comparator checks scalar/statistic result blocks including their result attributes, fields and bins, omitting run-level configuration metadata. Vector IDs are canonicalized using module, vector name and column specification; attributes and ordered sample tokens (including event numbers when present) are compared using SHA-256. Cross-vector interleaving is not asserted identical. Original CSV files are compared by SHA-256 with presence checked in both runs. Two LoRa packet-map CSV files are consistently absent in the fixed IEEE 802.11p case. This does not constitute raw .sca/.vec file byte equality.

## Observed results

- 24 successful executions in eight cases; 16 paired comparisons passed.
- 2,822 scalar records within 2,990 scalar/statistic blocks; 950 vector declarations and 164,674 vector samples per matrix, matched in both comparisons.
- 22 present CSV comparisons and two matched absences per comparison direction across the matrix.
- 330 decisions and 330 TX records; no selection/request mismatch.
- Eight configuration records, 497 feedback/timeout records, zero pending overlap records and eight normal finish records in ON runs.
- 296 telemetry and 34 critical messages. All six strategies and seven of nine decision reason categories were observed.

See `phase_b_validation.csv` for each case. The reason totals were LEARNING 100, ONLY_FEASIBLE 64, FIXED_STRATEGY 60, BEST_LINK 36, STATIC_HYBRID 30, NO_SINGLE_FEASIBLE 26 and EXPLORATION 14. LOWER_DELAY and MAX_UTILITY were not observed in this matrix.

The B11 nominal run (seed set 0) produced 20 LEARNING, nine ONLY_FEASIBLE and one EXPLORATION decisions; 21 DUAL and nine IEEE80211P selections; 30 IEEE 802.11p and 21 LoRa application-level requests. The theoretical 60-request always-dual reference yields a 15% request reduction. Thirty IEEE 802.11p and 13 LoRa feedback events were accepted, and eight LoRa timeouts applied. Pending flags at normal finish were zero. These observations do not establish eight physical packet losses or per-message delivery correlation. The nominal B03 and integrated runs matched 353 scalar records and all three original CSV files.

## Reproduction procedure

Use independent working directories for baseline and instrumented sources, with identical matched dependency installations and all tracked simulation inputs. Preserve the original historical workspace and results. The validated build command in each `simulation/` directory was `make MODE=release -j2` inside the revision Nix shell. Set `LD_LIBRARY_PATH` to the corresponding revision OMNeT++, INET, FLoRa, Veins and Veins INET library directories; verify with `ldd`. Use a NED path containing the run directory and the corresponding Veins, Veins INET, INET and FLoRa source directories, excluding historical paths. Use a new run directory with the tracked flat simulation inputs for every execution, and a fresh Veins SUMO launcher on localhost:9999 (do not stop unrelated processes occupying that port).

The simulation command template is:

```bash
"$EXE" -u Cmdenv -n "$NED_PATH" -f omnetpp.ini -c "$CONFIG" -r 0 \
  --seed-set="$SEED" --cmdenv-express-mode=false > simulation.log 2>&1
```

For instrumented runs add `'--**.acm.exp01DiagnosticsEnabled=false'` or `'--**.acm.exp01DiagnosticsEnabled=true'` before redirection. Do not pass this parameter to the uninstrumented baseline. Start Veins `bin/veins_launchd` with `-c "$(command -v sumo)" -p 9999 -b 127.0.0.1 -L launchd.log -v` and stop only the launcher started for that run after completion.

From the experiment directory, extract a diagnostic-enabled run into a new directory:

```bash
python3 parse_diagnostics.py /path/to/simulation.log /path/to/new-diagnostics
```

The supplied `validate_phase_b_results.py` rechecks an existing B12 directory containing `summary.json` and the eight case subdirectories, each with `baseline`, `off` and `on` run directories and extracted `on/diagnostics`. It does not build or launch a simulator. Run it as:

```bash
python3 validate_phase_b_results.py /path/to/b12-validation-directory
```

The private execution scripts and raw logs are retained separately. The public evidence manifest lists their hashes with relative evidence identifiers; raw logs, absolute personal paths, executables and dependency binaries are not added to Git. The exact source byte hashes refer to the validated working copies; checkout line-ending conversions may change byte hashes. The manifest records evidence as retained at documentation time; it does not retroactively prove historical provenance.

## Limitations and next steps

Equivalence applies only to the selected configurations and observed results. Each ON run initialized one ACM and recorded one normal finish. Multi-ACM interaction, overlapping pending flags, missing IEEE 802.11p application dispatch, ignored feedback branches and removal without finish() are not established by this matrix. LOWER_DELAY and MAX_UTILITY were not exercised. This is not exhaustive branch coverage, a performance benchmark, statistical superiority evidence or a validation of physical-layer airtime and feedback correctness. The earlier historical learning limit and observation window differ from the current nominal configuration. Phase C will implement controlled learning and transmission accounting tests before any algorithm correction or revised performance claim.
