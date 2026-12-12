"""Build the standalone framework and retain exact command output.

--check adds the offline repository checks, --deploy copies the loader and runtime into the game,
--smoke deploys, starts the game through Steam, waits for the framework load line and closes the game.
--live deploys into an owned copy of the game folder, starts it, creates a new world, runs a few feature
requests through the diagnostics channel and exits the game.
"""
from pathlib import Path
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
STEAM_GAME = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / 'Steam/steamapps/common/MMORPG Tycoon 2'
STEAM_APP = '486860'
SMOKE_TIMEOUT = 180
# The loader looks this export up by name and the runtime exports it, so both files carry the string.
# A WSOCK32.dll or MT2Framework.dll without it belongs to something else and is never overwritten.
FRAMEWORK_MARKER = b'MT2FW_InitInstalled'
parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('--core-only', action='store_true')
parser.add_argument('--configure-only', action='store_true')
parser.add_argument('--skip-tests', action='store_true', help='Skip CTest')
parser.add_argument('--check', action='store_true', help='Also run the Python, contract and roadmap checks')
parser.add_argument('--deploy', action='store_true', help='Copy WSOCK32.dll and MT2Framework.dll into the game folder')
parser.add_argument('--smoke', action='store_true', help='Deploy, start the game, wait for the framework load line, close the game')
parser.add_argument('--game', type=Path, default=Path(os.environ.get('MT2_GAME_DIR') or STEAM_GAME),
                    help='Game folder with MT2.exe (default: MT2_GAME_DIR or the Steam default path)')
parser.add_argument('--live', action='store_true',
                    help='Deploy into an owned game copy, create a world, run feature requests, exit the game')
parser.add_argument('--live-load', default='', metavar='PATH',
                    help='with --live: load save/<folder>/<file>.vrz from the owned profile instead of creating a new world')
parser.add_argument('--live-busy', type=int, default=0, metavar='N',
                    help='With --live, place N monsters around the camera focus and run the world at speed 3')
parser.add_argument('--live-seconds', type=float, default=0,
                    help='With --live, keep the new world running this long before the feature requests')
args = parser.parse_args()
args.deploy |= args.smoke or args.live
if (args.deploy or args.check) and (args.core_only or args.configure_only):
    parser.error('--check, --deploy, --smoke and --live need the full build')
# The live run creates worlds and removes objects in the profile; a Steam install holds a player's profile.
if args.live and 'steamapps' in (part.lower() for part in args.game.resolve().parts):
    parser.error(f'--live needs an owned copy of the game folder, not the Steam install {args.game}')


def fail(message):
    print('error: ' + message, flush=True)
    sys.exit(1)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def find_cmake():
    found = shutil.which('cmake')
    if found:
        return Path(found)
    vswhere = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
    if not vswhere.is_file():
        fail(f'cmake is not in PATH and {vswhere} is missing; install CMake or Visual Studio 2022 with C++')
    result = subprocess.run([str(vswhere), '-latest', '-products', '*', '-find',
                             r'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'],
                            capture_output=True, text=True, errors='replace')
    paths = result.stdout.splitlines()
    if result.returncode or not paths:
        fail(f'cmake is not in PATH and vswhere found no Visual Studio CMake (exit {result.returncode}): {result.stderr.strip()}')
    return Path(paths[0])


def game_processes(game):
    """PIDs of MT2.exe processes started from this game folder; other lab copies may run at the same time."""
    query = ("Get-CimInstance Win32_Process -Filter \"Name='MT2.exe'\" | "
             "ForEach-Object { '{0}|{1}' -f $_.ProcessId, $_.ExecutablePath }")
    result = subprocess.run(['powershell', '-NoProfile', '-Command', query], capture_output=True, text=True, errors='replace')
    if result.returncode != 0:
        listed = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq MT2.exe', '/NH'], capture_output=True, text=True, errors='replace')
        print(f'warn: MT2.exe paths unreadable (powershell exit {result.returncode}); treating every MT2.exe as this game', flush=True)
        return [int(line.split()[1]) for line in listed.stdout.splitlines() if line.startswith('MT2.exe')]
    target = os.path.normcase(str((game / 'MT2.exe').resolve()))
    found = []
    for line in result.stdout.splitlines():
        pid, _, path = line.strip().partition('|')
        if path and os.path.normcase(str(Path(path).resolve())) == target:
            found.append(int(pid))
    return found


def deploy(game):
    if not (game / 'MT2.exe').is_file():
        fail(f'no MT2.exe in {game}; pass --game or set MT2_GAME_DIR')
    if game_processes(game):
        fail(f'{game / "MT2.exe"} is running and holds the framework DLLs; close the game first')
    hashes = {}
    for name in ('WSOCK32.dll', 'MT2Framework.dll'):
        source, target = ROOT / 'build/bin/Release' / name, game / name
        if not source.is_file():
            fail(f'build output missing: {source}')
        if target.is_file() and FRAMEWORK_MARKER not in target.read_bytes():
            fail(f'{target} is not a framework file; move it away yourself, it is not overwritten')
        hashes[name] = sha256(source)
        try:
            # Unlink first: a Vortex hardlink would otherwise carry the new bytes into its staging copy.
            target.unlink(missing_ok=True)
            shutil.copy2(source, target)
        except OSError as error:
            fail(f'cannot write {target}: {error}')
        deployed = sha256(target)
        if deployed != hashes[name]:
            fail(f'{target} sha256={deployed} differs from build {source} sha256={hashes[name]}')
        print(f'info: deployed {source} -> {target} sha256={deployed}', flush=True)
    config = game / 'mt2fw.json'
    if config.is_file():
        print(f'info: kept existing {config}: {config.read_text(encoding="utf-8").strip()}', flush=True)
    else:
        config.write_text(json.dumps({'enabled': True, 'profile': str(game / 'mt2fw-profile')}) + '\n', encoding='utf-8')
        print(f'info: wrote {config} with profile {game / "mt2fw-profile"}', flush=True)
    return hashes


def smoke(game, hashes):
    profile = Path(json.loads((game / 'mt2fw.json').read_text(encoding='utf-8'))['profile'])
    version = json.loads((ROOT / 'api/contract.json').read_text(encoding='utf-8'))['framework_version']
    wanted = f'MT2 Mod Framework {version} loaded'
    bootstrap = profile / 'bootstrap.jsonl'
    bootstrap_start = bootstrap.stat().st_size if bootstrap.is_file() else 0
    started = time.time()
    os.startfile(f'steam://rungameid/{STEAM_APP}')
    print(f'info: started MT2 through Steam app {STEAM_APP}; waiting up to {SMOKE_TIMEOUT} s for "{wanted}" '
          f'in {profile / "game-data"}\\<account>\\log.txt', flush=True)
    found = None
    while not found and time.time() - started < SMOKE_TIMEOUT:
        time.sleep(1)  # polls the game log for the real signal; the loop ends as soon as the line exists
        # The game rewrites log.txt on start, so a file written after the launch holds only this run.
        for log in profile.glob('game-data/*/log.txt'):
            if log.stat().st_mtime >= started:
                line = next((line for line in log.read_text(encoding='utf-8', errors='replace').splitlines() if wanted in line), None)
                if line:
                    found = (log, line.strip())
    took = time.time() - started
    stop_game(game)
    if not found:
        tail = bootstrap.read_bytes()[bootstrap_start:].decode('utf-8', 'replace').strip() if bootstrap.is_file() else ''
        fail(f'no "{wanted}" after {took:.0f} s; bootstrap.jsonl since launch: {tail or "(nothing)"}')
    print(f'info: framework loaded after {took:.0f} s: {found[0]}: {found[1]}', flush=True)
    for name, digest in hashes.items():
        print(f'info: game runs {game / name} sha256={sha256(game / name)}, build sha256={digest}', flush=True)


def stop_game(game):
    pids = game_processes(game)
    if not pids:
        print(f'info: {game / "MT2.exe"} is not running', flush=True)
        return
    targets = [arg for pid in pids for arg in ('/PID', str(pid))]
    # taskkill without /F sends WM_CLOSE, so the game shuts down like a window close.
    result = subprocess.run(['taskkill', *targets], capture_output=True, text=True, errors='replace')
    print(f'info: asked MT2.exe pid {pids} to close (taskkill exit {result.returncode}) {result.stdout.strip()} {result.stderr.strip()}', flush=True)
    for _ in range(30):
        if not game_processes(game):
            print('info: MT2.exe exited', flush=True)
            return
        time.sleep(1)  # polls the process list; returns as soon as the game is gone
    result = subprocess.run(['taskkill', '/F', *targets], capture_output=True, text=True, errors='replace')
    print(f'warn: MT2.exe ignored the close request for 30 s; forced (taskkill exit {result.returncode})', flush=True)


def live(game, seconds=0, busy=0, load=''):
    """Run feature requests in an owned game copy through `<profile>/diagnostics/request.json`."""
    profile = Path(json.loads((game / 'mt2fw.json').read_text(encoding='utf-8'))['profile'])
    diag = profile / 'diagnostics'
    diag.mkdir(parents=True, exist_ok=True)
    world = 'MPTestLive' + datetime.now().strftime('%m%d%H%M%S')
    env = dict(os.environ, SteamAppId=STEAM_APP, SteamGameId=STEAM_APP)
    proc = subprocess.Popen([str(game / 'MT2.exe')], cwd=game, env=env)
    print(f'info: live started {game / "MT2.exe"} pid={proc.pid} profile={profile} world={world}', flush=True)

    def wait(what, seconds, probe):
        end = time.time() + seconds
        while True:
            value = probe()
            if value:
                return value
            if proc.poll() is not None:
                fail(f'live: game exited with code {proc.returncode} while waiting for {what}')
            if time.time() > end:
                fail(f'live: no {what} within {seconds} s')
            time.sleep(0.2)  # polls the profile files the game writes; returns as soon as they hold the answer

    def read(path):
        try:
            return json.loads(path.read_text(encoding='utf-8'))
        except (OSError, ValueError):
            return None  # absent or mid-write; the caller polls again

    status = wait('status.json from this process', 120, lambda: (s := read(profile / 'status.json')) and s.get('pid') == proc.pid and s)
    print(f'info: live framework {status.get("version")} ready, error={status.get("error")!r}', flush=True)

    def request(op, arguments=None, timeout=30):
        rid = os.urandom(8).hex()
        body = {'id': rid, 'pid': proc.pid, 'process_start_time': status['process_start_time'],
                'operation': op, 'arguments': arguments or {}}
        (diag / 'request.tmp').write_text(json.dumps(body), encoding='utf-8')
        # The game may hold request.json open while it reads the previous request; Windows then denies the rename.
        for attempt in range(50):
            try:
                os.replace(diag / 'request.tmp', diag / 'request.json')
                break
            except PermissionError:
                if attempt == 49:
                    raise
                print(f'info: live request file busy, retrying {op}', flush=True)
                time.sleep(0.1)
        return wait(f'response to {op}', timeout, lambda: (r := read(diag / 'response.json')) and r.get('id') == rid and r)

    def step(label, op, arguments, passed, seconds=0):
        """Send op until passed(response) or seconds run out; one try when seconds is 0."""
        end = time.time() + seconds
        while True:
            response = request(op, arguments)
            if passed(response):
                print(f'info: live {label} ok: {json.dumps(response.get("result"))[:300]}', flush=True)
                return response
            if time.time() >= end:
                fail(f'live {label} failed: {json.dumps(response)[:500]}')
            time.sleep(1)  # the world is still loading; asks again

    def leave_crash_report(seconds=120):
        """A crash in an earlier run makes the game open its crash report screen (mode 26) instead of the title."""
        end = time.time() + seconds
        dismissed = False
        while True:
            response = request('engine_status')
            result = response.get('result') or {}
            if response.get('ok') and not result.get('crash_report_active'):
                if dismissed:
                    print(f'info: live crash report closed, active mode {result.get("active_mode")}', flush=True)
                return
            if response.get('ok') and not dismissed:
                answer = request('dismiss_crash_report')
                if not answer.get('ok'):
                    fail(f'live crash report dismissal failed: {json.dumps(answer)[:500]}')
                print('info: live crash report from an earlier run found; dismissal requested', flush=True)
                dismissed = True
            if time.time() >= end:
                fail(f'live crash report screen still active: {json.dumps(response)[:500]}')
            time.sleep(1)  # engine status is not readable yet, or the title transition is still running

    def first(value, *names):
        """First key of value whose name contains one of names, for result shapes that differ by operation."""
        if isinstance(value, dict):
            for key, item in value.items():
                if any(name in key.lower() for name in names):
                    return item
        return None

    def populate(count):
        """Fill the new world with monsters so worker tasks run; every step logs its response and failures do not stop the run."""
        camera = request('camera.get')
        print(f'info: live busy camera {json.dumps(camera)[:300]}', flush=True)
        if not camera.get('ok'):
            print('warn: live busy camera unreadable; no monsters placed', flush=True)
            return
        cx, cy, cz = (camera['result'][k] for k in ('focus_x', 'focus_y', 'focus_z'))
        region = request('world.region', {'x': cx, 'z': cz})
        print(f'info: live busy region {json.dumps(region)[:600]}', flush=True)
        characters = request('gameplay.query', {'operation': 'characters.list', 'arguments': {}})
        rows = (characters.get('result') or []) if characters.get('ok') else []
        if isinstance(rows, dict):
            rows = first(rows, 'items', 'rows', 'characters') or []
        print(f'info: live busy characters ok={characters.get("ok")} count={len(rows)} first={json.dumps(rows[:2])[:600]}', flush=True)
        monster = next((row for row in rows if (row.get('handle') or {}).get('kind') == 1), None)
        if not monster:
            print('warn: live busy found no kind 1 character', flush=True)
            return
        side = max(1, int(count ** 0.5))

        def act(operation, arguments):
            answer = request('gameplay.action', {'operation': operation, 'arguments': arguments,
                                                 'mod_id': 'framework.live', 'mod_instance': 0})
            return answer['result']['id'] if answer.get('ok') else answer

        def settle(rid):
            for _ in range(20):
                status = request('actions.status', {'id': rid, 'mod_id': 'framework.live'})
                state = (status.get('result') or {}).get('status') if status.get('ok') else 'unreadable'
                if state not in ('accepted', None):
                    return state, status
                time.sleep(0.25)  # the action runs on a later game frame
            return 'pending', status

        def place(index, region_id, level):
            x, z = cx + (index % side - side / 2) * 4.0, cz + (index // side - side / 2) * 4.0
            return act('monsters.place', {'character': monster['handle'], 'region': region_id, 'rank': 0, 'level': level,
                                          'pose': {'position': [x, cy, z], 'rotation': [0.0, 0.0, 0.0, 1.0]}})

        # Monsters need an active Region: buy the unowned land under the camera focus.
        at = request('gameplay.query', {'operation': 'regions.at', 'arguments': {'x': cx, 'z': cz}})
        handle = at.get('result') if at.get('ok') else None
        print(f'info: live busy region at focus {json.dumps(at.get("result") if at.get("ok") else at)[:300]}', flush=True)
        if not isinstance(handle, dict):
            print('warn: live busy found no Region at the camera focus', flush=True)
            return
        rid = act('regions.purchase', {'handle': handle})
        state, status = settle(rid) if isinstance(rid, str) else ('rejected', rid)
        print(f'info: live busy purchase {state}: {json.dumps(status.get("result") if isinstance(status, dict) else status)[:300]}', flush=True)
        bounds = request('gameplay.query', {'operation': 'actors.regions', 'arguments': {}})
        rows_bounds = bounds.get('result') if bounds.get('ok') else []
        row = next((r for r in rows_bounds or [] if r.get('id') == handle['id']), None)
        level = row['minimum_level'] if row else 1
        rid = place(0, handle['id'], level)
        state, status = settle(rid) if isinstance(rid, str) else ('rejected', rid)
        print(f'info: live busy first monster region={handle["id"]} level={level}: {state} {json.dumps(status.get("result") if isinstance(status, dict) else status)[:300]}', flush=True)
        if state != 'confirmed':
            return
        chosen = (handle['id'], level)
        states = {'confirmed': 1}
        for index in range(1, count):
            rid = place(index, *chosen)
            state = settle(rid)[0] if isinstance(rid, str) else 'rejected'
            states[state] = states.get(state, 0) + 1
        print(f'info: live busy monsters region={chosen[0]} level={chosen[1]} {states}', flush=True)
        clock = request('time.set', {'paused': False, 'speed': 3.0})
        print(f'info: live busy clock {json.dumps(clock)[:200]}', flush=True)

    try:
        leave_crash_report()
        if load:
            # The title load is accepted once the title mode and its widgets are up.
            step('load', 'load', {'path': load}, lambda r: r['ok'], 180)
        else:
            step('prepare_world', 'prepare_world', {'name': world}, lambda r: r['ok'], 120)
            step('map layout', 'world_ready', {}, lambda r: r['ok'] and r['result']['ready'], 180)
            step('create_world', 'create_world', {'name': world}, lambda r: r['ok'])
        step('world loaded', 'world.status', {}, lambda r: r['ok'] and r['result']['loaded'], 240)
        if busy > 0:
            populate(busy)
        if load:
            clock = request('time.set', {'paused': False, 'speed': 3.0})
            print(f'info: live clock after load {json.dumps(clock)[:200]}', flush=True)
        if seconds > 0:
            end = time.time() + seconds
            sampled = 0.0
            while time.time() < end:
                time.sleep(min(5, max(0, end - time.time())))  # the world runs on its own; checks it stays loaded
                step('world still loaded', 'world.status', {}, lambda r: r['ok'] and r['result']['loaded'])
                if time.time() - sampled >= 30:
                    sampled = time.time()
                    simulation = request('world.simulation', {})
                    result = simulation.get('result') or {}
                    clock = result.get('clock') or {}
                    print(f'info: live simulation logged_in={result.get("logged_in_subscribers")} cash={result.get("cash")} '
                          f'clock={json.dumps(clock)[:160]} ok={simulation.get("ok")}', flush=True)
            print(f'info: live world ran {seconds:g} s', flush=True)
        for op in ('network.catalogue', 'network.snapshot'):
            step(op, 'gameplay.query', {'operation': op, 'arguments': {}}, lambda r: r['ok'])
        rows = step('objects.list', 'objects.list', {'limit': 16}, lambda r: r['ok'] and r['result'])['result']
        step('native remove', 'native_remove_once', {'handle': rows[0]['handle']},
             lambda r: r['ok'] and r['result']['status'] == 'confirmed')
        rid = step('capture', 'capture', {}, lambda r: r['ok'])['id']
        receipt = wait('capture.json', 30, lambda: (c := read(diag / 'capture.json')) and c.get('id') == rid and c)
        print(f'info: live capture {receipt["width"]}x{receipt["height"]} {receipt["path"]} sha256={receipt["sha256"]}', flush=True)
    finally:
        if proc.poll() is None:
            try:
                # The game accepts exit only on the idle title screen; at the title already, this request fails harmlessly.
                response = request('title', timeout=10)
                print(f'info: live return to title ok={response["ok"]} {response.get("error", "")}', flush=True)
                step('exit', 'exit', {}, lambda r: r['ok'], 120)
                proc.wait(30)
            except (SystemExit, subprocess.TimeoutExpired):
                print(f'warn: live game did not exit on request; killing pid {proc.pid}', flush=True)
                proc.kill()
                proc.wait()
        print(f'info: live game exited with code {proc.returncode}', flush=True)


build = ROOT / 'build'
logs = ROOT / 'artifacts' / datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
logs.mkdir(parents=True)
cmake = find_cmake()
print(f'info: cmake={cmake}', flush=True)
# CMake reads CMAKE_GENERATOR, CMAKE_<LANG>_COMPILER_LAUNCHER and CMAKE_BUILD_PARALLEL_LEVEL from the
# environment; CI sets them for Ninja Multi-Config with sccache. Without them the Visual Studio build stays.
generator = [] if os.environ.get('CMAKE_GENERATOR') else ['-G', 'Visual Studio 17 2022', '-A', 'x64']
parallel = [] if os.environ.get('CMAKE_BUILD_PARALLEL_LEVEL') else ['--parallel', '2']
print(f'info: generator={os.environ.get("CMAKE_GENERATOR") or "Visual Studio 17 2022"} '
      f'jobs={os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or 2} '
      f'launcher={os.environ.get("CMAKE_CXX_COMPILER_LAUNCHER") or "none"}', flush=True)
commands = [[str(cmake), '-S', str(ROOT), '-B', str(build), *generator,
             '-DMT2FW_GAME=' + ('OFF' if args.core_only else 'ON')]]
if not args.configure_only:
    commands += [[str(cmake), '--build', str(build), '--config', 'Release', *parallel]]
    if not args.skip_tests:
        commands += [[str(cmake.with_name('ctest.exe')), '--test-dir', str(build), '-C', 'Release', '--output-on-failure']]
if args.check:
    commands += [[sys.executable, '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_*.py'],
                 [sys.executable, 'tools/generate_docs.py', '--check'],
                 [sys.executable, 'tools/check_contract.py'],
                 [sys.executable, 'tools/render_roadmap.py', '--check']]
for index, command in enumerate(commands):
    path = logs / f'{index}.log'
    started = time.time()
    with path.open('w', encoding='utf-8') as stream:
        try:
            result = subprocess.run(command, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
        except OSError as error:
            fail(f'step={index} cannot start {command[0]}: {error}')
    print(f'{"error" if result.returncode else "info"}: step={index} exit={result.returncode} '
          f'seconds={time.time() - started:.1f} log={path} command={" ".join(command[:3])}', flush=True)
    if result.returncode:
        print('\n'.join(path.read_text(encoding='utf-8', errors='replace').splitlines()[-40:]))
        sys.exit(result.returncode)
if args.deploy:
    hashes = deploy(args.game.resolve())
    if args.smoke:
        smoke(args.game.resolve(), hashes)
    if args.live:
        live(args.game.resolve(), args.live_seconds, args.live_busy, args.live_load)
