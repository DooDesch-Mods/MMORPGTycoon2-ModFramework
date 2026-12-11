"""Name the first differing draw between two Framework tick trace dumps.

Both dumps come from tick-trace-*.json in the Framework diagnostics folder of
two peers. Ticks are aligned by step tick when both dumps carry one, else by
frame. Only the ticks that both rings still hold completely are compared.
Exit code 0: no difference, 1: difference, 2: unreadable input.
"""
from pathlib import Path
import argparse, json, sys

SCHEMA = 'mt2-tick-trace-v1'
COMPARED = ('phase', 'site', 'system', 'kind', 'counter', 'helper', 'caller_rva', 'state', 'extra')


def load(path):
    data = json.loads(Path(path).read_text(encoding='utf-8'))
    if data.get('schema') != SCHEMA:
        raise ValueError(f'{path}: not a {SCHEMA} dump')
    return data


def use_steps(left, right, key):
    if key != 'auto':
        return key == 'step'
    return all(any(entry['step'] for entry in dump['entries']) for dump in (left, right))


def ticks(dump, steps, workers):
    """Entries per (thread group, tick) in ring order, complete frames only."""
    grouped = {}
    complete = dump.get('complete_from_frame', 0)
    for entry in dump['entries']:
        if entry['frame'] < complete or (steps and not entry['step']):
            continue
        if not entry['main'] and not workers:
            continue
        group = 'main' if entry['main'] else 'worker'
        grouped.setdefault((group, entry['step'] if steps else entry['frame']), []).append(entry)
    return grouped


def first_difference(left, right, key='auto', workers=False):
    """Return None when the overlap matches, else the first differing draw."""
    steps = use_steps(left, right, key)
    a, b = ticks(left, steps, workers), ticks(right, steps, workers)
    if not a or not b:
        raise ValueError('a dump holds no comparable entries')
    low = max(min(tick for _, tick in a), min(tick for _, tick in b))
    high = min(max(tick for _, tick in a), max(tick for _, tick in b))
    if low > high:
        raise ValueError(f'the dumps share no tick: overlap {low}..{high} is empty')
    groups = ('main', 'worker') if workers else ('main',)
    for tick in range(low, high + 1):
        for group in groups:
            xs, ys = a.get((group, tick), []), b.get((group, tick), [])
            previous = None
            for index in range(max(len(xs), len(ys))):
                x = xs[index] if index < len(xs) else None
                y = ys[index] if index < len(ys) else None
                fields = ['missing'] if x is None or y is None else [f for f in COMPARED if x.get(f) != y.get(f)]
                if fields:
                    return {'key': 'step' if steps else 'frame', 'tick': tick, 'thread': group, 'index': index,
                            'fields': fields, 'left': x, 'right': y, 'previous': previous}
                previous = x
    return None


def describe(entry):
    if entry is None:
        return 'no entry'
    state = ','.join(f'{word:#x}' for word in entry['state'])
    where = entry['phase'] + ('/' + entry['site'] if entry['site'] != 'none' else '')
    system = f' system={entry["system"]}' if entry['system'] >= 0 else ''
    return (f'{entry["kind"]} {where}{system} counter={entry["counter"]} helper={entry["helper"]:#x} '
            f'caller=rva {entry["caller_rva"]:#x} state=[{state}] extra={entry["extra"]}')


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    parser.add_argument('--key', choices=('auto', 'step', 'frame'), default='auto', help='tick alignment (default: step when both dumps have one)')
    parser.add_argument('--workers', action='store_true', help='also compare worker-thread entries per tick')
    parser.add_argument('--json', action='store_true', help='print the result as JSON')
    args = parser.parse_args(argv)
    try:
        found = first_difference(load(args.left), load(args.right), args.key, args.workers)
    except (OSError, ValueError, KeyError) as error:
        print(f'error: {error}', file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(found, indent=2))
    elif found is None:
        print('info: no difference in the shared ticks')
    else:
        print(f'first difference: {found["key"]} {found["tick"]} {found["thread"]} draw {found["index"]}: {", ".join(found["fields"])}')
        print(f'  left:     {describe(found["left"])}')
        print(f'  right:    {describe(found["right"])}')
        if found['previous'] is not None:
            print(f'  previous: {describe(found["previous"])}')
    return 0 if found is None else 1


if __name__ == '__main__':
    sys.exit(main())
