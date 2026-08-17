# AH-V2X Reproducibility Guide

This document describes the software environment and execution procedures used
to reproduce the AH-V2X experiments reported in the accompanying paper.

## Software Environment

The simulations were developed and executed using:

- OMNeT++ 6.1.0
- INET 4.5.4
- Veins 5.3.1
- FLoRa 1.2.0
- SUMO
- Linux / WSL environment

The external frameworks are not distributed with AH-V2X and must be installed
separately.

A convenient workspace layout is:

```text
ahv2x-workspace/
|-- AH-V2X/
|   `-- simulation/
|-- inet-4.5.4/
|-- veins-5.3.1/
`-- flora-1.2.0/
```

The contents of the `simulation/` directory constitute the AH-V2X OMNeT++
simulation project.

---

## Build

From the AH-V2X repository, enter the simulation directory:

```bash
cd simulation
```

Build the project with:

```bash
make clean
make -j
```

The executable is expected at:

```text
out/clang-release/ahv2x
```

The compiler-specific output directory may differ if OMNeT++ is configured
with another toolchain.

---

## OMNeT++ Runtime Configuration

From the `simulation/` directory, the simulations use the following NED paths:

```text
.
../../inet-4.5.4/src
../../veins-5.3.1/src/veins
../../flora-1.2.0/src
```

Veins and FLoRa shared libraries are dynamically loaded.

A representative execution command is:

```bash
./out/clang-release/ahv2x \
-u Cmdenv \
-c <CONFIGURATION_NAME> \
-r <RUN_NUMBER> \
-n ".:../../inet-4.5.4/src:../../veins-5.3.1/src/veins:../../flora-1.2.0/src" \
-l ../../veins-5.3.1/out/clang-release/src/veins \
-l ../../flora-1.2.0/out/clang-release/src/flora \
omnetpp.ini
```

Replace `<CONFIGURATION_NAME>` with the desired OMNeT++ configuration and
`<RUN_NUMBER>` with the repetition index.

---

## Experiment 1: Distance-Dependent Reliability

Experiment 1 characterizes IEEE 802.11p and LoRa Packet Delivery Ratio (PDR)
as transmitter-receiver distance increases.

LoRa spreading factors SF7 through SF12 are evaluated independently. A refined
IEEE 802.11p characterization evaluates the 500--600 m region using 20-m
increments.

The repository includes:

```text
scripts/run_distance_sweep.sh
scripts/run_11p_distance_sweep.sh
scripts/refine_11p_500_600.sh
```

Summary outputs are available in:

```text
results-summary/distance11p_summary.csv
results-summary/distance11p_refined_summary.csv
results-summary/distance_sweep_summary.csv
results-summary/sf_distance_summary.csv
```

---

## Experiment 2: Density and Network Load

Experiment 2 varies the number of simultaneously active vehicles from 10 to
100 and evaluates the resulting communication behavior and offered load.

The reported LoRa characterization uses SF12 with a 10-s message interval.

The repository includes:

```text
scripts/run_load_11p_sweep.sh
scripts/run_load_11p_final_sweep.sh
scripts/run_load_lora_final_sweep.sh
```

Summary outputs are available in:

```text
results-summary/load11p_final_summary.csv
results-summary/loadlora_final_summary.csv
```

---

## Experiment 3: Adaptive Interface Selection

Experiment 3 evaluates the following communication strategies:

- IEEE 802.11p Only
- LoRa Only
- Static Hybrid
- Best-Link Adaptive
- AH-V2X requirement-aware adaptive selection

The corresponding configurations are defined in:

```text
simulation/omnetpp.ini
```

Mixed-traffic and observation-window configurations include:

```text
MixedComplementaryUtility
MixedComplementaryBestLink
MixedUtilityN10
MixedUtilityN20
MixedUtilityN40
```

A representative AH-V2X execution from the `simulation/` directory is:

```bash
./out/clang-release/ahv2x \
-u Cmdenv \
-c MixedComplementaryUtility \
-r 0 \
-n ".:../../inet-4.5.4/src:../../veins-5.3.1/src/veins:../../flora-1.2.0/src" \
-l ../../veins-5.3.1/out/clang-release/src/veins \
-l ../../flora-1.2.0/out/clang-release/src/flora \
omnetpp.ini
```

Ten independent repetitions can be executed with:

```bash
for R in $(seq 0 9)
do
    ./out/clang-release/ahv2x \
    -u Cmdenv \
    -c MixedComplementaryUtility \
    -r "$R" \
    -n ".:../../inet-4.5.4/src:../../veins-5.3.1/src/veins:../../flora-1.2.0/src" \
    -l ../../veins-5.3.1/out/clang-release/src/veins \
    -l ../../flora-1.2.0/out/clang-release/src/flora \
    omnetpp.ini
done
```

---

## Main ACM Parameters

The reference AH-V2X configuration uses:

| Parameter | Value |
|---|---:|
| Observation window | 20 outcomes |
| Initial learning phase | 20 Dual decisions |
| Exploration period | Every 10 adaptive decisions |
| IEEE 802.11p feedback timeout | 100 ms |
| LoRa feedback timeout | 3 s |
| Critical reliability requirement | 0.95 |
| Critical latency requirement | 100 ms |
| Telemetry reliability requirement | 0.90 |
| Telemetry latency requirement | 1 s |
| Critical-message probability | 0.30 |
| Application payload | 50 bytes |

Observation-window sensitivity is additionally evaluated for 10, 20, and 40
outcomes.

---

## Simulation Duration and Repetitions

Experiments 1 and 2 use a simulation duration of 610 s.

Experiment 3 uses a simulation duration of 300 s.

Each reported configuration uses 10 independent runs.

---

## Output Files

OMNeT++ generates raw simulation outputs including:

```text
*.sca
*.vec
*.vci
```

Raw outputs and execution logs are excluded from the Git repository to avoid
distributing large intermediate files.

Compact CSV summaries used in the analysis are provided in:

```text
results-summary/
```

---

## Statistical Analysis

The AH-V2X and Best-Link Adaptive comparison uses matching repetition indices
for paired analysis.

The reported statistical analysis includes:

- paired Student's t-test;
- Wilcoxon signed-rank test;
- Cohen's dz effect size.

Statistical significance is assessed at alpha = 0.05.

---

## External Dependencies

OMNeT++, INET, Veins, FLoRa, and SUMO are external dependencies and are not
included in this repository.

Users must obtain the corresponding versions separately and comply with their
respective licenses.

---

## Artifact Scope

This repository contains the AH-V2X-specific source code, NED definitions,
OMNeT++ configurations, SUMO scenarios, experiment scripts, compact result
summaries, and documentation required to inspect and reproduce the reported
methodology.
