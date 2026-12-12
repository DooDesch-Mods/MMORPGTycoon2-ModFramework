"""Every Framework hook inside MT2.exe has a name in the pinned route catalog.

Plugins resolve a hooked game function only through that catalog, so a hook on
an unnamed target hides the function's original body from them. The runtime
refuses such a hook at install; this test finds it before a build ships.
"""
import json
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
ADAPTER = ROOT / 'adapters/mt2'

# Forms that carry the target RVA at the hook site.
DIRECT = re.compile(r'(?<![\w:.>])hook\(\s*reinterpret_cast<void\*>\(image\s*\+\s*(0x[0-9a-f]+)\)')
VECTOR = re.compile(r'\{\s*reinterpret_cast<void\*>\(image(?:\.load\(\))?\s*\+\s*(0x[0-9a-f]+)\)\s*,\s*'
                    r'reinterpret_cast<void\*>\(&?\w+\)\s*,\s*reinterpret_cast<void\*\*>')
ATTACH = re.compile(r'attach\("[^"]+",(0x[0-9a-f]+)')
TARGET = re.compile(r'(?:auto\*?|const auto)\s+target\s*=\s*reinterpret_cast<void\*>\(image\s*\+\s*(0x[0-9a-f]+)\)')
MODULE = re.compile(r'auto\s+(\w+)\s*=\s*reinterpret_cast<unsigned char\*>\(GetModuleHandleW\(nullptr\)\)\s*\+\s*(0x[0-9a-f]+);')
CALL = re.compile(r'(?<![\w:.>])hook\(\s*([^,]+),')

# Targets resolved elsewhere: the catalog name each one must have.
RESOLVED = {'mt2::game_update()': 'game.update'}
# Targets in other modules (SDL, PhysicsFS, kernel32), which have no MT2.exe RVA.
FOREIGN = ('reinterpret_cast<void*>(GetProcAddress(',)
# Loop variables whose targets come from a hooks() vector matched by VECTOR.
VECTOR_ITEMS = ('item.target',)


def sources():
    for path in sorted(ADAPTER.glob('*.cpp')) + sorted(ADAPTER.glob('*.inc')):
        yield path, path.read_text(encoding='utf-8')


class FrameworkHookCatalogTests(unittest.TestCase):
    def setUp(self):
        targets = json.loads((ADAPTER / 'multiplayer-catalog.json').read_text(encoding='utf-8'))['targets']
        self.names = {row['name']: row for row in targets}
        self.rvas = {row['rva']: row for row in targets}

    def hook_sites(self):
        """Return (file, rva) for every hook target and fail on a call form this test cannot resolve."""
        sites, unresolved = [], []
        for path, text in sources():
            module = {name: int(rva, 16) for name, rva in MODULE.findall(text)}
            local = [int(rva, 16) for rva in TARGET.findall(text)]
            sites += [(path.name, int(rva, 16)) for rva in DIRECT.findall(text) + VECTOR.findall(text) + ATTACH.findall(text)]
            sites += [(path.name, rva) for rva in local + list(module.values())]
            for line in text.splitlines():
                if line.lstrip().startswith(('void hook(', '//')):
                    continue
                for argument in CALL.findall(line):
                    argument = argument.strip()
                    if (DIRECT.search(f'hook({argument},') or argument in RESOLVED or argument.startswith(FOREIGN)
                            or argument in VECTOR_ITEMS or argument in module or (argument == 'target' and local)
                            or argument == 'target' and 'attach=' in text):
                        continue
                    unresolved.append(f'{path.name}: hook({argument}, ...)')
        self.assertEqual(unresolved, [], 'hook call form without a resolvable MT2.exe target; teach this test its RVA source')
        return sites

    def test_every_framework_hook_target_has_a_catalog_name(self):
        missing = sorted({f'{name}: 0x{rva:x}' for name, rva in self.hook_sites() if rva not in self.rvas})
        self.assertEqual(missing, [])

    def test_resolved_hook_targets_have_their_names(self):
        for name in RESOLVED.values():
            self.assertIn(name, self.names)

    def test_framework_hook_entries_are_shared(self):
        # Framework hooks publish as shared routes; plugins read them and never own them.
        hooked = {rva for _, rva in self.hook_sites()}
        private = sorted(row['name'] for rva, row in self.rvas.items()
                         if rva in hooked and not row['shared'] and not row['name'].startswith('mp.'))
        self.assertEqual(private, [])

    def test_default_rng_seed_is_named(self):
        self.assertEqual(self.rvas[0xa06510]['name'], 'framework.rng.seed-value')
        self.assertIs(self.rvas[0xa06510]['shared'], True)


if __name__ == '__main__':
    unittest.main()
