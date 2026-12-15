"""Copy the production Ordered Run body for compilation against bounded native test doubles."""
import argparse
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('source', type=Path)
parser.add_argument('output', type=Path)
args = parser.parse_args()
body = (args.source / 'determinism_ordered_run.inc').read_text(encoding='utf-8')
assert body.count('namespace ordered_run {') == 1, 'Ordered Run namespace'
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(body, encoding='utf-8', newline='\n')
