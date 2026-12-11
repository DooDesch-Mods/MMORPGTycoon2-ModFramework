"""Check that the adapter has one step driver: one module set, one Gate, one Go entry (step_runtime::go_entry).

The private lab frame runs on top of the production driver. A second copy of
the shared step modules would give the lab its own hooks and state again.
"""
from pathlib import Path
import re
import sys

SHARED = (
    "determinism_rng_trace.inc",
    "determinism_presentation_rng.inc",
    "determinism_timer_step.inc",
    "determinism_motion_probe.inc",
    "determinism_loading_dispatch.inc",
    "determinism_task_boundary.inc",
    "determinism_bootstrap_boundary.inc",
)
DRIVER = "native_step_runtime.inc"
LAB = "determinism_native.inc"


def main() -> int:
    adapter = Path(sys.argv[1]) / "adapters" / "mt2"
    sources = {path.name: path.read_text(encoding="utf-8") for path in adapter.iterdir()
               if path.suffix in {".inc", ".cpp", ".h"}}
    failures: list[str] = []
    checks = 0

    def include_sites(name: str) -> list[str]:
        pattern = re.compile(r'^\s*#include\s+"' + re.escape(name) + r'"', re.MULTILINE)
        return [file for file, text in sources.items() for _ in pattern.finditer(text)]

    for module in SHARED:
        checks += 1
        sites = include_sites(module)
        if sites != [DRIVER]:
            failures.append(f"{module} must be included once, by {DRIVER}; found in {sites}")

    checks += 1
    lab_sites = include_sites(LAB)
    if lab_sites != [DRIVER]:
        failures.append(f"{LAB} must be included once, by {DRIVER}; found in {lab_sites}")
    else:
        driver = sources[DRIVER]
        checks += 1
        lab_at = driver.index(f'#include "{LAB}"')
        if driver.rfind("namespace step_runtime {", 0, lab_at) < 0 or driver.find("}", lab_at) < 0:
            failures.append(f"{LAB} must be included inside namespace step_runtime")

    checks += 1
    gates = [file for file, text in sources.items()
             for _ in re.finditer(r"^\s*(?:mt2::determinism::Gate|Control)\s+control\s*;", text, re.MULTILINE)]
    if gates != [DRIVER]:
        failures.append(f"one frame Gate must be declared, in {DRIVER}; found in {gates}")

    go_hook = re.compile(r"hook\(reinterpret_cast<void\*>\(image\+0x95f890\),reinterpret_cast<void\*>\(&([\w:]+)\)")
    targets = sorted({match.group(1) for text in sources.values() for match in go_hook.finditer(text)})
    checks += 1
    if not targets or any(target not in {"go_entry", "step_runtime::go_entry"} for target in targets):
        failures.append(f"every coreGame::Go hook must enter step_runtime::go_entry; found {targets}")

    for failure in failures:
        print(f"error: {failure}", file=sys.stderr)
    if failures:
        return 1
    print(f"PASS {checks} one-step-driver checks")
    return 0


if __name__ == "__main__":
    sys.exit(main())
