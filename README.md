# AH-V2X

**Adaptive Hybrid V2X Communication Architecture**

Simulation artifact accompanying the paper:

> **Beyond LoRa vs. IEEE 802.11p: Requirement-Aware Adaptive Communication for V2X**

AH-V2X is a requirement-aware hybrid V2X architecture that integrates
IEEE 802.11p and LoRa as complementary communication interfaces. Its
Adaptive Communication Manager (ACM) performs message-level runtime selection
among IEEE 802.11p, LoRa, and Dual transmission according to application
requirements and recent interface observations.

The repository contains the simulation code, scenarios, experiment scripts,
and summarized results used in the experimental evaluation.

---

## Simulation Environment

The experiments were developed using:

- OMNeT++ 6.1.0
- INET 4.5.4
- Veins 5.3.1
- FLoRa 1.2.0
- SUMO

The simulations were executed in a Linux environment.

---

## Repository Structure

```text
AH-V2X/
|-- simulation/
|   |-- AdaptiveCommunicationManager.cc
|   |-- AdaptiveCommunicationManager.ned
|   |-- AHV2X11pVehicleApp.cc
|   |-- AHV2X11pVehicleApp.h
|   |-- AHV2X11pVehicleApp.ned
|   |-- AHV2X11pRSUApp.cc
|   |-- AHV2X11pRSUApp.h
|   |-- AHV2X11pRSUApp.ned
|   |-- AHV2XVehicle.ned
|   |-- AHV2XLoRaNic.ned
|   |-- AHV2XInetMobility.ned
|   |-- AHV2XScenario.ned
|   |-- RSUExampleScenario.ned
|   |-- omnetpp.ini
|   `-- SUMO scenario files
|
|-- scripts/
|   |-- run_11p_distance_sweep.sh
|   |-- run_distance_sweep.sh
|   |-- refine_11p_500_600.sh
|   |-- run_load_11p_sweep.sh
|   |-- run_load_11p_final_sweep.sh
|   `-- run_load_lora_final_sweep.sh
|
|-- results-summary/
|   |-- distance11p_refined_summary.csv
|   |-- distance11p_summary.csv
|   |-- distance_sweep_summary.csv
|   |-- sf_distance_summary.csv
|   |-- load11p_final_summary.csv
|   |-- loadlora_final_summary.csv
|   `-- final_common_results.csv
|
|-- docs/
|   `-- REPRODUCIBILITY.md
|
|-- CITATION.cff
|-- LICENSE
`-- README.md
```

---

## AH-V2X Communication Model

For each outgoing application message, the ACM evaluates the recent
communication behavior of IEEE 802.11p and LoRa against message-specific
reliability and latency requirements.

Three transmission modes are available:

- **IEEE 802.11p**
- **LoRa**
- **Dual**, in which the same application message is transmitted through both
  interfaces.

The ACM maintains class-specific reliability observations so that the
suitability of an interface for one traffic class does not automatically
determine its suitability for another.

Dual transmission is used selectively for initial learning, periodic
exploration, and redundancy fallback rather than as the permanent operating
mode.

---

## Message Profiles

The adaptive experiments consider two application requirement profiles.

| Message class | Reliability requirement | Latency requirement |
|---|---:|---:|
| Critical | 0.95 | 100 ms |
| Telemetry | 0.90 | 1 s |

The mixed-traffic experiments use a critical-message probability of 0.30.

---

## Main Radio Parameters

| Parameter | IEEE 802.11p | LoRa |
|---|---:|---:|
| Carrier frequency | 5.890 GHz | 868 MHz |
| Bandwidth | 10 MHz | 125 kHz |
| Transmit power | 20 mW (~13 dBm) | 14 dBm |
| Receiver sensitivity | Model-dependent | -137 dBm |
| Propagation model | SimplePathloss (alpha = 2.0) | LoRaLogNormalShadowing |
| Data rate | 6 Mbps | SF-dependent |
| Spreading factor | -- | SF7-SF12 |
| Coding rate | -- | 4/5 |

The application payload used by the ACM implementation is **50 bytes** by
default.

---

## Experimental Evaluation

The evaluation is organized into three main experiments.

### Experiment 1: Distance-Dependent Reliability

The first experiment characterizes the Packet Delivery Ratio (PDR) of
IEEE 802.11p and LoRa as transmitter-receiver distance increases.

LoRa spreading factors SF7 through SF12 are evaluated independently. A
refined IEEE 802.11p sweep is additionally performed between 500 m and 600 m
using 20-m increments.

The resulting data are summarized in:

```text
results-summary/distance11p_summary.csv
results-summary/distance11p_refined_summary.csv
results-summary/distance_sweep_summary.csv
results-summary/sf_distance_summary.csv
```

### Experiment 2: Density and Network Load

The second experiment evaluates communication behavior as the number of
simultaneously active vehicles and the resulting offered traffic increase.

The number of vehicles ranges from 10 to 100. The reported LoRa load
experiment uses SF12 with a 10-s message interval.

The corresponding summarized results are available in:

```text
results-summary/load11p_final_summary.csv
results-summary/loadlora_final_summary.csv
```

### Experiment 3: Adaptive Interface Selection

The third experiment evaluates AH-V2X against fixed and adaptive
communication strategies under stationary, mobility, degraded-link, and
mixed-traffic conditions.

The evaluated strategies include:

- IEEE 802.11p Only
- LoRa Only
- Static Hybrid
- Best-Link Adaptive
- AH-V2X requirement-aware adaptive selection

The ACM uses:

- observation window: 20 outcomes;
- initial learning phase: 20 Dual decisions;
- exploration period: every 10 adaptive decisions;
- IEEE 802.11p feedback timeout: 100 ms;
- LoRa feedback timeout: 3 s.

Observation-window sensitivity is additionally evaluated for window sizes
10, 20, and 40.

---

## Evaluation Metrics

The principal metrics reported in the paper are:

- Packet Delivery Ratio (PDR);
- maximum tested distance satisfying selected PDR thresholds;
- Collision Ratio (CR);
- Below-Sensitivity Ratio (BSR);
- communication delay;
- interface-selection fractions;
- physical-radio transmission count;
- transmission cost per generated application message;
- Requirement Satisfaction Ratio (RSR);
- class-specific RSR for critical and telemetry traffic.

For the paired comparison between AH-V2X and Best-Link Adaptive, the same
repetition indices are compared using paired statistical analysis.

---

## Repetitions and Simulation Time

Each reported configuration uses **10 independent simulation runs**.

Experiments 1 and 2 use a simulation duration of **610 s**, while the
adaptive-selection experiments use **300 s**.

---

## Running the Experiments

The repository includes scripts used for the distance and network-load
experiments in the `scripts/` directory.

The simulation configuration is provided in:

```text
simulation/omnetpp.ini
```

Before running the experiments, OMNeT++, INET, Veins, FLoRa, and SUMO must be
installed and configured consistently with the versions listed above.

Detailed build and reproduction commands will be provided in
`docs/REPRODUCIBILITY.md`.

---

## Result Summaries

The `results-summary/` directory contains compact CSV summaries derived from
the simulation outputs used in the analysis.

Raw OMNeT++ `.sca`, `.vec`, `.vci`, and execution log files are intentionally
excluded from the Git repository to avoid distributing large intermediate
simulation outputs with the source-code release.

---

## Reproducibility

The repository is intended to provide the simulation artifacts necessary to
inspect and reproduce the experimental methodology reported in the
accompanying paper.

Detailed reproduction instructions are provided in:

```text
docs/REPRODUCIBILITY.md
```

---

## Citation

If you use AH-V2X in academic work, please cite the archived software release:

Charles, F., & Arantes, D. (2026). AH-V2X: Adaptive Hybrid V2X Communication
Architecture (Version 1.0.0) [Computer software]. Zenodo.
https://doi.org/10.5281/zenodo.21971958

The accompanying research paper is currently under submission.

---

## License

License information is provided in the `LICENSE` file.

---

## Authors

- **Fabienne Charles**
- **David Arantes**

AH-V2X research artifact.
