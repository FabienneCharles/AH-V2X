#!/usr/bin/env python3
"""Recheck existing EXP01 Phase B paired regression results, without running a simulation."""
import argparse
import csv
import hashlib
import json
import shlex
from collections import Counter
from pathlib import Path

CSV_FILES = ('tx_packet_map.csv', 'rx_packet_map.csv', 'distance_tx.csv')
KINDS = ('CONFIG', 'DECISION', 'TX', 'FEEDBACK', 'PENDING', 'TERMINATION')

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

def report(message):
    print(message, flush=True)

def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()

def result_path(directory, config, suffix):
    path = directory / 'results' / f'{config}-#0.{suffix}'
    require(path.is_file(), 'Missing result: ' + str(path))
    return path

def scalar_records(path):
    # Compare complete scalar/statistic blocks, including fields, bins and result attributes.
    blocks = []
    current = None
    for raw in path.read_text().splitlines():
        line = raw.strip()
        if not line:
            continue
        key = line.split(None, 1)[0]
        if key in {'scalar', 'statistic', 'parameter'}:
            if current is not None:
                blocks.append(tuple(current))
            current = [line]
        elif key in {'attr', 'field', 'bin'} and current is not None:
            current.append(line)
        elif key in {'version', 'run', 'itervar', 'config', 'param', 'par'}:
            if current is not None:
                blocks.append(tuple(current))
                current = None
        elif key not in {'attr', 'field', 'bin'}:
            raise ValueError(f'Unsupported scalar record: {line[:120]}')
    if current is not None:
        blocks.append(tuple(current))
    require(bool(blocks), 'No scalar or statistic records: ' + str(path))
    return Counter(blocks)

def vector_records(path):
    # Canonicalize vector IDs by module/name/column specification. Keep sample order,
    # event numbers, simulation times, values and vector attributes exactly as recorded.
    vectors = {}
    current = None
    with path.open(encoding='utf-8') as f:
        for number, raw in enumerate(f, 1):
            line = raw.strip()
            if not line:
                continue
            first = line.split(None, 1)[0]
            if first == 'vector':
                parts = shlex.split(line)
                require(len(parts) == 5 and parts[1] not in vectors, f'Invalid vector declaration at {path}:{number}')
                current = {'key': tuple(parts[2:]), 'attrs': [], 'hash': hashlib.sha256(), 'count': 0}
                vectors[parts[1]] = current
            elif first == 'attr':
                if current is not None:
                    current['attrs'].append(line)
            elif first in {'version', 'run', 'itervar', 'config', 'param', 'par'}:
                current = None
            elif first.isdigit():
                parts = line.split()
                require(first in vectors, f'Unknown vector ID at {path}:{number}')
                v = vectors[first]
                require(len(parts) == len(v['key'][-1]) + 1, f'Unexpected vector columns at {path}:{number}')
                v['hash'].update(('\t'.join(parts[1:]) + '\n').encode())
                v['count'] += 1
                current = None
            else:
                raise ValueError(f'Unsupported vector record at {path}:{number}: {line[:120]}')
    return Counter((v['key'], tuple(sorted(v['attrs'])), v['count'], v['hash'].hexdigest()) for v in vectors.values())

def compare(a, b, config):
    left, right = scalar_records(result_path(a, config, 'sca')), scalar_records(result_path(b, config, 'sca'))
    require(left == right, f'Scalar/statistic mismatch: {a.name}/{b.name}; differences: {list((left-right).items())[:3]} / {list((right-left).items())[:3]}')
    va, vb = vector_records(result_path(a, config, 'vec')), vector_records(result_path(b, config, 'vec'))
    require(va == vb, f'Vector mismatch: {a.name}/{b.name}; differences: {list((va-vb).items())[:3]} / {list((vb-va).items())[:3]}')
    csv_status = {}
    for name in CSV_FILES:
        ap, bp = a / name, b / name
        require(ap.exists() == bp.exists(), f'CSV presence mismatch: {name}')
        if ap.exists():
            require(digest(ap) == digest(bp), f'CSV content mismatch: {name}')
            csv_status[name] = 'IDENTICAL'
        else:
            csv_status[name] = 'ABSENT_IN_BOTH'
    metrics = {'scalarStatisticBlocks': sum(left.values()), 'scalarRecords': sum(n for k,n in left.items() if k[0].startswith('scalar ')),
               'vectorDeclarations': sum(va.values()), 'vectorSamples': sum(k[2]*n for k,n in va.items()), 'csv': csv_status}
    report(f'PASS: {a.name} vs {b.name}: {json.dumps(metrics)}')
    return metrics

def read_rows(directory, kind):
    with (directory / (kind.lower() + '.csv')).open(newline='', encoding='utf-8') as f:
        return list(csv.DictReader(f))

def check_trace(directory, counts, config, seed):
    data = {k: read_rows(directory, k) for k in KINDS}
    require({k:len(v) for k,v in data.items()} == counts, 'Extracted diagnostic counts differ')
    configs = {r['acmModuleId']:r for r in data['CONFIG']}
    for cfg in configs.values():
        require(cfg['configName'] == config and cfg['seedSet'] == str(seed) and cfg['runNumber'] == '0', 'Unexpected runtime configuration or seed')
    decisions, requests = {}, {}
    for kind, dest in [('DECISION',decisions), ('TX',requests)]:
        for row in data[kind]:
            key = (row['acmModuleId'], int(row['decisionIndex']))
            require(key not in dest, 'Duplicate decision/TX identity')
            dest[key] = row
    require(decisions.keys() == requests.keys(), 'Decision/TX identity mismatch')
    reasons = Counter()
    strategies = Counter()
    classes = Counter()
    for module, cfg in configs.items():
        indices = sorted(i for m,i in decisions if m == module)
        require(indices == list(range(1, len(indices)+1)), 'Decision index discontinuity')
        previous = (0,0)
        for i in indices:
            d,t = decisions[module,i],requests[module,i]
            reason = d['decisionReason']
            strategy = d['strategyMode']
            require(strategy == cfg['strategyMode'], 'Strategy configuration mismatch')
            require(d['messageClass'] in {'CRITICAL','TELEMETRY'}, 'Invalid message class')
            reasons[reason] += 1
            strategies[strategy] += 1
            classes[d['messageClass']] += 1
            label = d['selectedInterface']
            require(label in {'IEEE80211P','LORA','DUAL'}, 'Unexpected selection')
            selected = {'IEEE80211P':(1,0),'LORA':(0,1),'DUAL':(1,1)}[label]
            require(d['simulationTime'] == t['simulationTime'], 'Decision/TX time mismatch')
            require(tuple(int(t[k]) for k in ('selected11p','selectedLoRa')) == selected, 'Selection label mismatch')
            before = tuple(int(t[k]) for k in ('sent11pBefore','sentLoRaBefore'))
            after = tuple(int(t[k]) for k in ('sent11pAfter','sentLoRaAfter'))
            delta = tuple(int(t[k]) for k in ('requested11p','requestedLoRa'))
            require(before == previous and tuple(a-b for a,b in zip(after,before)) == delta, 'Request counter discontinuity')
            require(int(t['totalRequests']) == sum(delta), 'Request total mismatch')
            require(delta == (selected[0]*int(t['app11pAvailable']),selected[1]), 'Dispatch counter mismatch')
            require(int(t['selectionMatchesRequests']) == int(delta == selected), 'Selection/request flag mismatch')
            previous = after
            fixed = {'11P_ONLY':('FIXED_STRATEGY','IEEE80211P'),'LORA_ONLY':('FIXED_STRATEGY','LORA'),'STATIC_HYBRID':('STATIC_HYBRID','DUAL')}
            if strategy in fixed:
                require((reason,label) == fixed[strategy], 'Fixed strategy mismatch')
                require(d['learningDecisionCounter'] == d['adaptiveDecisionCounter'] == '0', 'Fixed strategy phase counters changed')
            else:
                limit, period = int(cfg['learningDecisionLimit']),int(cfg['explorationPeriod'])
                require(int(d['learningDecisionCounter']) == min(i,limit) and int(d['adaptiveDecisionCounter']) == max(0,i-limit), 'Adaptive phase counter mismatch')
                if i <= limit:
                    require((reason,label) == ('LEARNING','DUAL'), 'Learning decision mismatch')
                elif (i-limit)%period == 0:
                    require((reason,label) == ('EXPLORATION','DUAL'), 'Exploration decision mismatch')
                else:
                    valid = {'ADAPTIVE':{'LOWER_DELAY','ONLY_FEASIBLE','NO_SINGLE_FEASIBLE'},'UTILITY_ADAPTIVE':{'MAX_UTILITY','ONLY_FEASIBLE','NO_SINGLE_FEASIBLE'},'BEST_LINK_ADAPTIVE':{'BEST_LINK'}}
                    require(strategy in valid and reason in valid[strategy], 'Unexpected adaptive decision reason')
                    require((label == 'DUAL') == (reason == 'NO_SINGLE_FEASIBLE'), 'Fallback classification mismatch')
    require(all(r['correlation'] == 'UNVERIFIED' for r in data['FEEDBACK']+data['PENDING']), 'Unexpected correlation claim')
    # Dynamic modules may be removed without finish(); record coverage, not an assumed failure.
    return {'reasons':dict(reasons),'strategies':dict(strategies),'messageClasses':dict(classes),'acmConfigurations':len(configs),'finishRecords':len(data['TERMINATION']), 'selectionRequestMismatches':sum(t['selectionMatchesRequests']=='0' for t in requests.values())}

def validate(directory):
    summary = json.loads((directory / 'summary.json').read_text())
    require(summary['status'] == 'PASS' and len(summary['cases']) == summary['plannedCases'] == 8, 'Incomplete matrix')
    for case in summary['cases']:
        require(case['status'] == 'PASS', 'Unsuccessful case')
        root = directory / case['case']
        for left, right in [('baseline', 'off'), ('off', 'on')]:
            require(compare(root / left, root / right, case['config']) == case['comparison'], 'Comparison summary mismatch')
        diagnostics = root / 'on' / 'diagnostics'
        manifest = json.loads((diagnostics / 'manifest.json').read_text())
        require(manifest['sourceLogSHA256'] == digest(root / 'on' / 'simulation.log'), 'Source log checksum mismatch')
        require(manifest['recordCounts'] == case['diagnosticCounts'], 'Diagnostic count mismatch')
        require(check_trace(diagnostics, case['diagnosticCounts'], case['config'], case['seedSet']) == case['trace'], 'Trace summary mismatch')
    print('PASS: All eight saved regression cases rechecked.')

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory', type=Path, help='Existing B12 validation directory')
    validate(cli.parse_args().directory)
