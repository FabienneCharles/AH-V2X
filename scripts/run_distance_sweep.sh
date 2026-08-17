#!/bin/bash

set -e

cd ~/ahv2x-workspace/ahv2x-sim

NEDPATH=".:../inet-4.5.4/src:../veins-5.3.1/src/veins:../veins-5.3.1/subprojects/veins_inet/src/veins_inet:../veins-5.3.1/subprojects/veins_inet/examples/veins_inet:../flora-1.2.0/src"

DISTANCES="100 200 300 400 500 600 700 800 900 1000 1200 1400 1600 1800 2000"
SFS="7 8 9 10 11 12"

DETAIL="distance_sweep_repetitions.csv"

echo "SF,DistanceNominal,Run,DepartPos,DistanceReal,TX,RX,BelowSensitivity,Collisions,PDR_percent" > "$DETAIL"

cp distance.rou.xml distance.rou.xml.before-final-sweep
cp AdaptiveCommunicationManager.cc AdaptiveCommunicationManager.cc.before-final-sweep

for SF in $SFS
do
    echo
    echo "=================================================="
    echo " CONFIGURANDO SF${SF}"
    echo "=================================================="

    sed -i -E \
    "s/radio->loRaSF = [0-9]+;/radio->loRaSF = ${SF};/" \
    AdaptiveCommunicationManager.cc

    sed -i -E \
    "s/loraTag->setSpreadFactor\([0-9]+\);/loraTag->setSpreadFactor(${SF});/" \
    AdaptiveCommunicationManager.cc

    grep -n -E \
    "loRaSF =|setSpreadFactor" \
    AdaptiveCommunicationManager.cc

    echo "Compilando SF${SF}..."
    make -j$(nproc) >/dev/null

    for DIST in $DISTANCES
    do
        # Gateway está em x=2000.
        # Veins mostrou offset aproximado de +25m no eixo X.
        # Para obter distância real próxima da nominal no lado esquerdo:
        #
        # x_veins ~= departPos + 25
        #
        # então:
        # departPos ~= 2000 - DIST - 25
        #
        DEPART=$(awk -v d="$DIST" 'BEGIN {printf "%.0f", 1975-d}')

        if [ "$DEPART" -lt 0 ]; then
            DEPART=0
        fi

        echo
        echo "--------------------------------------------------"
        echo "SF${SF} - Distancia nominal ${DIST} m"
        echo "departPos=${DEPART}"
        echo "--------------------------------------------------"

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
            echo "SF${SF} D=${DIST}m Run=${RUN}"

            rm -f tx_packet_map.csv
            rm -f rx_packet_map.csv

            ./out/clang-release/ahv2x \
            -u Cmdenv \
            -c DistanceExperiment \
            -r "$RUN" \
            -n "$NEDPATH" \
            -l ../veins-5.3.1/out/clang-release/src/veins \
            -l ../veins-5.3.1/subprojects/veins_inet/out/clang-release/src/veins_inet \
            -l ../flora-1.2.0/out/clang-release/src/flora \
            -l ../inet-4.5.4/out/clang-release/src/INET \
            omnetpp.ini \
            > /dev/null 2>&1

            SCA="results/DistanceExperiment-#${RUN}.sca"

            if [ -f tx_packet_map.csv ]; then
                TX=$(wc -l < tx_packet_map.csv)
            else
                TX=0
            fi

            if [ -f rx_packet_map.csv ]; then
                RX=$(wc -l < rx_packet_map.csv)
            else
                RX=0
            fi

            BELOW=$(awk '
            $1=="scalar" &&
            $2=="AHV2XScenario.loRaGW.LoRaGWNic.radio.receiver" &&
            $3=="rcvBelowSensitivity" {
                print $4
            }' "$SCA")

            COLL=$(awk '
            $1=="scalar" &&
            $2=="AHV2XScenario.loRaGW.LoRaGWNic.radio.receiver" &&
            $3=="numCollisions" {
                print $4
            }' "$SCA")

            BELOW=${BELOW:-0}
            COLL=${COLL:-0}

            REALDIST=$(awk -F, '
            {
                sum += $7
                n++
            }
            END {
                if (n > 0)
                    printf "%.3f", sum/n
                else
                    printf "0"
            }' tx_packet_map.csv 2>/dev/null || echo "0")

            PDR=$(awk -v rx="$RX" -v tx="$TX" '
            BEGIN {
                if (tx > 0)
                    printf "%.6f", 100*rx/tx
                else
                    printf "0"
            }')

            echo \
            "$SF,$DIST,$RUN,$DEPART,$REALDIST,$TX,$RX,$BELOW,$COLL,$PDR" \
            >> "$DETAIL"
        done
    done
done

python3 - <<'PY'
import csv
import math
from collections import defaultdict

rows = []

with open("distance_sweep_repetitions.csv") as f:
    for r in csv.DictReader(f):
        for k in [
            "SF",
            "DistanceNominal",
            "Run",
            "DepartPos",
            "TX",
            "RX",
            "BelowSensitivity",
            "Collisions"
        ]:
            r[k] = int(r[k])

        for k in [
            "DistanceReal",
            "PDR_percent"
        ]:
            r[k] = float(r[k])

        rows.append(r)

groups = defaultdict(list)

for r in rows:
    groups[(r["SF"], r["DistanceNominal"])].append(r)

with open("distance_sweep_summary.csv", "w", newline="") as f:
    w = csv.writer(f)

    w.writerow([
        "SF",
        "DistanceNominal",
        "MeanDistanceReal",
        "TotalTX",
        "TotalRX",
        "AggregatePDR_percent",
        "MeanPDR_percent",
        "StdPDR_percent",
        "MinPDR_percent",
        "MaxPDR_percent",
        "MeanBelowSensitivity",
        "MeanCollisions"
    ])

    for key in sorted(groups):
        sf, dist = key
        g = groups[key]

        total_tx = sum(x["TX"] for x in g)
        total_rx = sum(x["RX"] for x in g)

        agg_pdr = (
            100.0 * total_rx / total_tx
            if total_tx else 0.0
        )

        pdrs = [x["PDR_percent"] for x in g]

        mean_pdr = sum(pdrs) / len(pdrs)

        if len(pdrs) > 1:
            variance = sum(
                (x - mean_pdr) ** 2
                for x in pdrs
            ) / (len(pdrs) - 1)

            std_pdr = math.sqrt(variance)
        else:
            std_pdr = 0.0

        mean_dist = sum(
            x["DistanceReal"] for x in g
        ) / len(g)

        mean_below = sum(
            x["BelowSensitivity"] for x in g
        ) / len(g)

        mean_coll = sum(
            x["Collisions"] for x in g
        ) / len(g)

        w.writerow([
            sf,
            dist,
            f"{mean_dist:.3f}",
            total_tx,
            total_rx,
            f"{agg_pdr:.6f}",
            f"{mean_pdr:.6f}",
            f"{std_pdr:.6f}",
            f"{min(pdrs):.6f}",
            f"{max(pdrs):.6f}",
            f"{mean_below:.3f}",
            f"{mean_coll:.3f}"
        ])

print("distance_sweep_summary.csv criado.")
PY

echo
echo "=================================================="
echo " SWEEP FINALIZADO"
echo "=================================================="
echo
column -s, -t distance_sweep_summary.csv
