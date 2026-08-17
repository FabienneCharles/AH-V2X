#!/bin/bash

set -e

cd ~/ahv2x-workspace/ahv2x-sim

NEDPATH=".:../inet-4.5.4/src:../veins-5.3.1/src/veins:../veins-5.3.1/subprojects/veins_inet/src/veins_inet:../veins-5.3.1/subprojects/veins_inet/examples/veins_inet:../flora-1.2.0/src"

DISTANCES="100 200 300 400 500 600 700 800 900 1000 1200 1400 1600 1800 2000"

DETAIL="distance11p_repetitions.csv"

echo "DistanceNominal,Run,DepartPos,TX,RX,PDR_percent,SNIRLost,RXTXLost,DroppedMac" > "$DETAIL"

cp distance.rou.xml distance.rou.xml.before-11p-sweep

for DIST in $DISTANCES
do
    DEPART=$(awk -v d="$DIST" 'BEGIN {printf "%.0f", 1975-d}')

    if [ "$DEPART" -lt 0 ]; then
        DEPART=0
    fi

    echo
    echo "=========================================="
    echo " 802.11p - Distancia nominal ${DIST} m"
    echo " departPos=${DEPART}"
    echo "=========================================="

    cat > distance.rou.xml <<ROUTE
<routes>

    <vType id="vtype0"
           accel="2.6"
           decel="4.5"
           sigma="0"
           length="5"
           maxSpeed="13.89"/>

    <route id="distanceRoute"
           edges="distanceEdge"/>

    <vehicle id="veh0"
             type="vtype0"
             route="distanceRoute"
             depart="0"
             departPos="${DEPART}"
             departSpeed="0">

        <stop lane="distanceEdge_0"
              endPos="${DEPART}"
              duration="610"/>
    </vehicle>

</routes>
ROUTE

    for RUN in 0 1 2 3 4 5 6 7 8 9
    do
        echo "D=${DIST}m Run=${RUN}"

        ./out/clang-release/ahv2x \
        -u Cmdenv \
        -c Distance11pExperiment \
        -r "$RUN" \
        -n "$NEDPATH" \
        -l ../veins-5.3.1/out/clang-release/src/veins \
        -l ../veins-5.3.1/subprojects/veins_inet/out/clang-release/src/veins_inet \
        -l ../flora-1.2.0/out/clang-release/src/flora \
        -l ../inet-4.5.4/out/clang-release/src/INET \
        omnetpp.ini \
        > /dev/null 2>&1

        SCA="results/Distance11pExperiment-#${RUN}.sca"

        TX=$(awk '
        $1=="scalar" &&
        $2=="AHV2XScenario.node[0].appl" &&
        $3=="generatedWSMs" {
            print $4
        }' "$SCA")

        RX=$(awk '
        $1=="scalar" &&
        $2=="AHV2XScenario.rsu[0].appl" &&
        $3=="receivedWSMs" {
            print $4
        }' "$SCA")

        SNIR=$(awk '
        $1=="scalar" &&
        $2=="AHV2XScenario.rsu[0].nic.mac1609_4" &&
        $3=="SNIRLostPackets" {
            print $4
        }' "$SCA")

        RXTX=$(awk '
        $1=="scalar" &&
        $2=="AHV2XScenario.rsu[0].nic.mac1609_4" &&
        $3=="RXTXLostPackets" {
            print $4
        }' "$SCA")

        DROP=$(awk '
        $1=="scalar" &&
        $2=="AHV2XScenario.rsu[0].nic.mac1609_4" &&
        $3=="DroppedPacketsInMac" {
            print $4
        }' "$SCA")

        TX=${TX:-0}
        RX=${RX:-0}
        SNIR=${SNIR:-0}
        RXTX=${RXTX:-0}
        DROP=${DROP:-0}

        PDR=$(awk -v rx="$RX" -v tx="$TX" '
        BEGIN {
            if (tx > 0)
                printf "%.6f", 100*rx/tx
            else
                printf "0"
        }')

        echo \
        "$DIST,$RUN,$DEPART,$TX,$RX,$PDR,$SNIR,$RXTX,$DROP" \
        >> "$DETAIL"
    done
done

python3 - <<'PY'
import csv
import math
from collections import defaultdict

rows = []

with open("distance11p_repetitions.csv") as f:
    for r in csv.DictReader(f):
        for k in [
            "DistanceNominal",
            "Run",
            "DepartPos",
            "TX",
            "RX",
            "SNIRLost",
            "RXTXLost",
            "DroppedMac"
        ]:
            r[k] = int(r[k])

        r["PDR_percent"] = float(r["PDR_percent"])
        rows.append(r)

groups = defaultdict(list)

for r in rows:
    groups[r["DistanceNominal"]].append(r)

with open("distance11p_summary.csv", "w", newline="") as f:
    w = csv.writer(f)

    w.writerow([
        "DistanceNominal",
        "TotalTX",
        "TotalRX",
        "AggregatePDR_percent",
        "MeanPDR_percent",
        "StdPDR_percent",
        "MinPDR_percent",
        "MaxPDR_percent",
        "MeanSNIRLost",
        "MeanRXTXLost",
        "MeanDroppedMac"
    ])

    for dist in sorted(groups):
        g = groups[dist]

        total_tx = sum(x["TX"] for x in g)
        total_rx = sum(x["RX"] for x in g)

        agg = 100.0 * total_rx / total_tx if total_tx else 0.0

        pdrs = [x["PDR_percent"] for x in g]
        mean = sum(pdrs) / len(pdrs)

        if len(pdrs) > 1:
            var = sum((x-mean)**2 for x in pdrs) / (len(pdrs)-1)
            std = math.sqrt(var)
        else:
            std = 0.0

        mean_snir = sum(x["SNIRLost"] for x in g) / len(g)
        mean_rxtx = sum(x["RXTXLost"] for x in g) / len(g)
        mean_drop = sum(x["DroppedMac"] for x in g) / len(g)

        w.writerow([
            dist,
            total_tx,
            total_rx,
            f"{agg:.6f}",
            f"{mean:.6f}",
            f"{std:.6f}",
            f"{min(pdrs):.6f}",
            f"{max(pdrs):.6f}",
            f"{mean_snir:.3f}",
            f"{mean_rxtx:.3f}",
            f"{mean_drop:.3f}"
        ])

print("distance11p_summary.csv criado.")
PY

echo
echo "=========================================="
echo " 802.11p SWEEP FINALIZADO"
echo "=========================================="
echo

column -s, -t distance11p_summary.csv
