#!/bin/bash
set -e

cd ~/ahv2x-workspace/ahv2x-sim

NEDPATH=".:../inet-4.5.4/src:../veins-5.3.1/src/veins:../veins-5.3.1/subprojects/veins_inet/src/veins_inet:../veins-5.3.1/subprojects/veins_inet/examples/veins_inet:../flora-1.2.0/src"

OUT="loadlora_final_results.csv"

echo "Vehicles,Run,TX,RX,PDR_percent,Collisions,CollisionRate_percent,BelowSensitivity,BelowSensitivityRate_percent" > "$OUT"

cp density.rou.xml density.rou.xml.before-lora-final-sweep

for N in 10 20 30 40 50 60 70 80 90 100
do
    echo
    echo "=========================================="
    echo " LoRa SF12 - N=${N}"
    echo "=========================================="

    python3 - "$N" <<'PY'
import sys

N = int(sys.argv[1])

# Same fixed footprint used in the final IEEE 802.11p experiment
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

    for i, pos in enumerate(positions):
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

print(
    f"density.rou.xml criado: "
    f"N={N}, min={positions[0]:.2f}, max={positions[-1]:.2f}"
)
PY

    for RUN in $(seq 0 9)
    do
        echo "N=${N} Run=${RUN}"

        rm -f "results/LoadLoRaFinalExperiment-#${RUN}.sca"
        rm -f "results/LoadLoRaFinalExperiment-#${RUN}.vec"
        rm -f tx_packet_map.csv

        LOG="loadlora_N${N}_R${RUN}.log"
        rm -f "$LOG"

        ./out/clang-release/ahv2x \
        -u Cmdenv \
        -c LoadLoRaFinalExperiment \
        -r "$RUN" \
        -n "$NEDPATH" \
        -l ../veins-5.3.1/out/clang-release/src/veins \
        -l ../veins-5.3.1/subprojects/veins_inet/out/clang-release/src/veins_inet \
        -l ../flora-1.2.0/out/clang-release/src/flora \
        -l ../inet-4.5.4/out/clang-release/src/INET \
        omnetpp.ini > "$LOG" 2>&1

        if ! grep -q "Simulation time limit reached" "$LOG"
        then
            echo
            echo "ERRO: N=${N} Run=${RUN} nao chegou a 610 s."
            tail -40 "$LOG"
            exit 1
        fi

        if grep -q -E \
        "Received frame from upper layer while already transmitting|<!> Error:" \
        "$LOG"
        then
            echo
            echo "ERRO encontrado em N=${N} Run=${RUN}:"
            grep -E \
            "Received frame from upper layer while already transmitting|<!> Error:" \
            "$LOG"
            exit 1
        fi

        SCA="results/LoadLoRaFinalExperiment-#${RUN}.sca"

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
collisions = 0
below = 0

with open(sca) as f:
    for line in f:

        m = re.match(
            r'scalar AHV2XScenario\.node\[\d+\]\.acm sentLoRa (\d+)',
            line
        )
        if m:
            tx += int(m.group(1))
            continue

        m = re.match(
            r'scalar AHV2XScenario\.networkServer\.app\[0\] totalReceivedPackets (\d+)',
            line
        )
        if m:
            rx = int(m.group(1))
            continue

        m = re.match(
            r'scalar AHV2XScenario\.loRaGW\.LoRaGWNic\.radio\.receiver numCollisions (\d+)',
            line
        )
        if m:
            collisions = int(m.group(1))
            continue

        m = re.match(
            r'scalar AHV2XScenario\.loRaGW\.LoRaGWNic\.radio\.receiver rcvBelowSensitivity (\d+)',
            line
        )
        if m:
            below = int(m.group(1))

pdr = 100.0 * rx / tx if tx else 0.0
collision_rate = 100.0 * collisions / tx if tx else 0.0
below_rate = 100.0 * below / tx if tx else 0.0

with open(out, "a", newline="") as f:
    w = csv.writer(f)
    w.writerow([
        N,
        run,
        tx,
        rx,
        f"{pdr:.6f}",
        collisions,
        f"{collision_rate:.6f}",
        below,
        f"{below_rate:.6f}"
    ])

print(
    f"  TX={tx} "
    f"RX={rx} "
    f"PDR={pdr:.3f}% "
    f"Collisions={collisions} "
    f"CollisionRate={collision_rate:.3f}% "
    f"BelowSensitivity={below}"
)
PY

    done
done


python3 - <<'PY'
import csv
import statistics
from collections import defaultdict

data = defaultdict(list)

with open("loadlora_final_results.csv") as f:
    for r in csv.DictReader(f):
        data[int(r["Vehicles"])].append(r)

with open("loadlora_final_summary.csv", "w", newline="") as f:
    w = csv.writer(f)

    w.writerow([
        "Vehicles",
        "TotalTX",
        "TotalRX",
        "AggregatePDR_percent",
        "MeanPDR_percent",
        "StdPDR_percent",
        "MeanCollisions",
        "TotalCollisions",
        "CollisionRate_percent",
        "MeanBelowSensitivity",
        "TotalBelowSensitivity",
        "BelowSensitivityRate_percent"
    ])

    for n in sorted(data):
        rows = data[n]

        total_tx = sum(int(r["TX"]) for r in rows)
        total_rx = sum(int(r["RX"]) for r in rows)
        total_coll = sum(int(r["Collisions"]) for r in rows)
        total_below = sum(int(r["BelowSensitivity"]) for r in rows)

        pdrs = [
            float(r["PDR_percent"])
            for r in rows
        ]

        aggregate_pdr = (
            100.0 * total_rx / total_tx
            if total_tx else 0.0
        )

        mean_pdr = statistics.mean(pdrs)

        std_pdr = (
            statistics.stdev(pdrs)
            if len(pdrs) > 1 else 0.0
        )

        mean_collisions = statistics.mean(
            int(r["Collisions"])
            for r in rows
        )

        collision_rate = (
            100.0 * total_coll / total_tx
            if total_tx else 0.0
        )

        mean_below = statistics.mean(
            int(r["BelowSensitivity"])
            for r in rows
        )

        below_rate = (
            100.0 * total_below / total_tx
            if total_tx else 0.0
        )

        w.writerow([
            n,
            total_tx,
            total_rx,
            f"{aggregate_pdr:.6f}",
            f"{mean_pdr:.6f}",
            f"{std_pdr:.6f}",
            f"{mean_collisions:.3f}",
            total_coll,
            f"{collision_rate:.6f}",
            f"{mean_below:.3f}",
            total_below,
            f"{below_rate:.6f}"
        ])

print("loadlora_final_summary.csv criado.")
PY

mv density.rou.xml.before-lora-final-sweep density.rou.xml

echo
echo "=========================================="
echo " LORA LOAD SWEEP FINALIZADO"
echo "=========================================="

column -s, -t loadlora_final_summary.csv
