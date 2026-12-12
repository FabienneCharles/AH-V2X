#!/usr/bin/env python3
"""Convert one diagnostic-enabled simulation log into traceable CSV files."""
import argparse
import csv
import hashlib
import json
import re
from collections import defaultdict
from pathlib import Path

KINDS = ("CONFIG", "DECISION", "TX", "FEEDBACK", "PENDING", "TERMINATION")
MARKER = re.compile(r"\[EXP01_(" + "|".join(KINDS) + r")\]\s*")
KEY = re.compile(r"[A-Za-z][A-Za-z0-9_]*")


def parse(log, output):
    raw = log.read_bytes()
    records = defaultdict(list)
    configs = {}
    ordinal = 0
    for number, line in enumerate(raw.decode("utf-8").splitlines(), 1):
        match = MARKER.search(line)
        if not match:
            continue
        ordinal += 1
        kind = match.group(1)
        row = {"recordOrdinal": str(ordinal), "sourceLine": str(number)}
        for token in line[match.end():].split():
            key, sep, value = token.partition("=")
            if not sep or not KEY.fullmatch(key) or not value or key in row:
                raise ValueError(f"Malformed diagnostic at line {number}: {token!r}")
            row[key] = value
        module = row.get("acmModuleId")
        if module is None:
            raise ValueError(f"Missing ACM identifier at line {number}")
        if kind == "CONFIG":
            if module in configs:
                raise ValueError(f"Repeated configuration for ACM {module}")
            for key in ("runIdentifier", "configName", "runNumber", "seedSet", "acmModulePath"):
                if key not in row:
                    raise ValueError(f"Missing {key} at line {number}")
            configs[module] = row
        records[kind].append(row)
    if not configs:
        raise ValueError("No EXP01_CONFIG records. Expected one diagnostic-enabled run.")
    if len({r["runIdentifier"] for r in configs.values()}) != 1:
        raise ValueError("Multiple run identifiers. Supply one log per run.")
    for kind in KINDS:
        for row in records[kind]:
            cfg = configs.get(row["acmModuleId"])
            if cfg is None or cfg["acmModulePath"] != row.get("acmModulePath"):
                raise ValueError(f"Unknown ACM identity at line {row['sourceLine']}")
            for key in ("runIdentifier", "configName", "runNumber", "seedSet"):
                if key in row and row[key] != cfg[key]:
                    raise ValueError(f"Inconsistent {key} at line {row['sourceLine']}")
                row[key] = cfg[key]
    output.mkdir(parents=False, exist_ok=False)
    for kind in KINDS:
        rows = records[kind]
        fields = list(dict.fromkeys([
            "runIdentifier", "configName", "runNumber", "seedSet", "acmModuleId",
            "acmModulePath", "recordOrdinal", "sourceLine",
            *(key for row in rows for key in row)
        ]))
        with (output / (kind.lower() + ".csv")).open("x", newline="", encoding="utf-8") as f:
            writer = csv.DictWriter(f, fieldnames=fields, restval="")
            writer.writeheader()
            writer.writerows(rows)
    manifest = {
        "sourceLog": str(log.resolve()),
        "sourceLogSHA256": hashlib.sha256(raw).hexdigest(),
        "recordCounts": {kind: len(records[kind]) for kind in KINDS},
        "missingFields": "Empty CSV fields denote fields not present in the source record.",
        "feedbackCorrelation": "Current ACM context only; no verified application-message correlation.",
        "scope": "Extraction only; not a scientific validation or completion check."
    }
    with (output / "manifest.json").open("x", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
        f.write("\n")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("output", type=Path, help="New output directory; must not exist")
    args = cli.parse_args()
    parse(args.log, args.output)
