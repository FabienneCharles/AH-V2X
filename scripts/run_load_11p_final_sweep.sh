#!/bin/bash
set -e

cd ~/ahv2x-workspace/ahv2x-sim

NEDPATH=".:../inet-4.5.4/src:../veins-5.3.1/src/veins:../veins-5.3.1/subprojects/veins_inet/src/veins_inet:../veins-5.3.1/subprojects/veins_inet/examples/veins_inet:../flora-1.2.0/src"

OUT="load11p_final_results.csv"

echo "Vehicles,Run,TX,RX,PDR_percent,SNIRLost,RXTXLost,DroppedMac,ChannelBusy" > "$OUT"

for N in 10 20 30 40 50 60 70 80 90 100
do
    echo
    echo "=========================================="
    echo " IEEE 802.11p - N=${N}"
    echo "=========================================="

    python3 - "$N" <<'PY'
import sys

N = int(sys.argv[1])

# Fixed spatial footprint for all densities.
# Only the number of vehicles changes.
min_pos = 1675.0
max_pos = 2275.0

if N == 1:
    positions = [1975.0]
else:
    spacing = (max_pos - min_pos) / (N - 1)
    positions = [
        min_pos + i * spacing
        for i in range(N)
    ]

with open("density.rou.xml", "w") as f:
    f.write("""<routes>

    <vType id="vtype0"
           accel="2.6"
           decel="4.5"
           sigma="0"
           length="5"
           minGap="1"
           maxSpeed="13.89"/>

    <route id="densityRoute"
           edges="distanceEdge"/>

""")

    for i in range(N):
        pos = positions[i]

        f.write(f"""    <vehicle id="veh{i}"
             type="vtype0"
             route="densityRoute"
             depart="0"
             departPos="{pos:.2f}"
             departSpeed="0">

        <stop lane="distanceEdge_0"
              endPos="{pos:.2f}"
              duration="610"/>
    </vehicle>

""")

    f.write("</routes>\n")
PY

    for RUN in $(seq 0 9)
    do
        echo "N=${N} Run=${RUN}"

        ./out/clang-release/ahv2x \
        -u Cmdenv \
        -c Load11pFinalExperiment \
        -r "$RUN" \
        -n "$NEDPATH" \
        -l ../veins-5.3.1/out/clang-release/src/veins \
        -l ../veins-5.3.1/subprojects/veins_inet/out/clang-release/src/veins_inet \
        -l ../flora-1.2.0/out/clang-release/src/flora \
        -l ../inet-4.5.4/out/clang-release/src/INET \
        omnetpp.ini \
        > /dev/null 2>&1

        SCA="results/Load11pFinalExperiment-#${RUN}.sca"

        python3 - "$N" "$RUN" "$SCA" "$OUT" <<'PY'
import sys
import re
import csv

N = int(sys.argv[1])
run = int(sys.argv[2])
sca = sys.argv[3]
out = sys.argv[4]

tx = 0
rx = 0
snir = 0
rxtx = 0
drop = 0
busy = 0.0

with open(sca) as f:
    for line in f:

        m = re.match(
            r'scalar AHV2XScenario\.node\[\d+\]\.appl generatedWSMs (\d+)',
            line
        )
        if m:
            tx += int(m.group(1))

        m = re.match(
            r'scalar AHV2XScenario\.rsu\[0\]\.appl receivedWSMs (\d+)',
            line
        )
        if m:
            rx = int(m.group(1))

        m = re.match(
            r'scalar AHV2XScenario\.rsu\[0\]\.nic\.mac1609_4 SNIRLostPackets (\d+)',
            line
        )
        if m:
            snir = int(m.group(1))

        m = re.match(
            r'scalar AHV2XScenario\.rsu\[0\]\.nic\.mac1609_4 RXTXLostPackets (\d+)',
            line
        )
        if m:
            rxtx = int(m.group(1))

        m = re.match(
            r'scalar AHV2XScenario\.rsu\[0\]\.nic\.mac1609_4 DroppedPacketsInMac (\d+)',
            line
        )
        if m:
            drop = int(m.group(1))

        m = re.match(
            r'scalar AHV2XScenario\.rsu\[0\]\.nic\.mac1609_4 channelBusy:timeavg ([0-9.eE+-]+)',
            line
        )
        if m:
            busy = float(m.group(1))

pdr = 100.0 * rx / tx if tx else 0.0

with open(out, "a", newline="") as f:
    csv.writer(f).writerow([
        N,
        run,
        tx,
        rx,
        f"{pdr:.6f}",
        snir,
        rxtx,
        drop,
        f"{busy:.9f}"
    ])
PY

    done
done

python3 - <<'PY'
import csv
import statistics
from collections import defaultdict

groups = defaultdict(list)

with open("load11p_final_results.csv") as f:
    for r in csv.DictReader(f):
        groups[int(r["Vehicles"])].append(r)

with open("load11p_final_summary.csv", "w", newline="") as f:

    w = csv.writer(f)

    w.writerow([
        "Vehicles",
        "TotalTX",
        "TotalRX",
        "AggregatePDR_percent",
        "MeanPDR_percent",
        "StdPDR_percent",
        "MeanSNIRLost",
        "MeanRXTXLost",
        "MeanDroppedMac",
        "MeanChannelBusy"
    ])

    for n in sorted(groups):

        g = groups[n]

        tx = sum(int(r["TX"]) for r in g)
        rx = sum(int(r["RX"]) for r in g)

        pdrs = [
            float(r["PDR_percent"])
            for r in g
        ]

        snir = [
            int(r["SNIRLost"])
            for r in g
        ]

        rxtx = [
            int(r["RXTXLost"])
            for r in g
        ]

        drops = [
            int(r["DroppedMac"])
            for r in g
        ]

        busy = [
            float(r["ChannelBusy"])
            for r in g
        ]

        aggregate = 100.0 * rx / tx if tx else 0.0

        w.writerow([
            n,
            tx,
            rx,
            f"{aggregate:.6f}",
            f"{statistics.mean(pdrs):.6f}",
            f"{statistics.stdev(pdrs):.6f}",
            f"{statistics.mean(snir):.3f}",
            f"{statistics.mean(rxtx):.3f}",
            f"{statistics.mean(drops):.3f}",
            f"{statistics.mean(busy):.9f}"
        ])

print("load11p_final_summary.csv criado.")
PY

echo
echo "=========================================="
echo " IEEE 802.11p LOAD SWEEP FINALIZADO"
echo "=========================================="

column -s, -t load11p_final_summary.csv
