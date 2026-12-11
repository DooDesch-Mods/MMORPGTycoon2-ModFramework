from pathlib import Path
import contextlib, io, json, sys, tempfile, unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import trace_diff


def entry(frame, step, sequence, main=True, state=(1, 2, 3, 4), caller=0x1700aa):
    return {'frame': frame, 'step': step, 'sequence': sequence, 'phase': 'systems' if main else 'worker', 'site': 'none',
            'kind': 'draw', 'main': main, 'system': 2 if main else -1, 'counter': 0, 'thread': 7, 'helper': 0xa068a0,
            'caller_rva': caller, 'state': list(state), 'extra': 0}


def dump(entries, complete=0):
    return {'schema': 'mt2-tick-trace-v1', 'reason': 'request', 'complete_from_frame': complete, 'entries': entries}


def peer(first_frame=1, first_step=10, ticks=3, draws=3):
    rows = []
    for tick in range(ticks):
        for sequence in range(draws):
            # first_step 0 is a peer outside the step driver: no step ticks.
            step = first_step + tick if first_step else 0
            rows.append(entry(first_frame + tick, step, sequence, state=(tick, sequence, 0, 0)))
    return dump(rows)


class TraceDiffTests(unittest.TestCase):
    def test_identical_dumps_match(self):
        self.assertIsNone(trace_diff.first_difference(peer(), peer()))

    def test_names_first_differing_draw(self):
        left, right = peer(), peer()
        right['entries'][4]['state'][3] = 99
        right['entries'][7]['caller_rva'] = 1
        found = trace_diff.first_difference(left, right)
        self.assertEqual((found['key'], found['tick'], found['index'], found['fields']), ('step', 11, 1, ['state']))
        self.assertEqual(found['previous'], left['entries'][3])

    def test_steps_align_peers_with_different_frame_counts(self):
        self.assertIsNone(trace_diff.first_difference(peer(first_frame=1), peer(first_frame=500)))
        with self.assertRaises(ValueError):
            trace_diff.first_difference(peer(first_frame=1), peer(first_frame=500), key='frame')

    def test_frames_align_without_step_ticks(self):
        left, right = peer(first_step=0), peer(first_step=0)
        right['entries'][2]['helper'] = 0xa06600
        found = trace_diff.first_difference(left, right)
        self.assertEqual((found['key'], found['tick'], found['index'], found['fields']), ('frame', 1, 2, ['helper']))

    def test_missing_draw_and_missing_tick(self):
        left, right = peer(), peer()
        del right['entries'][5]
        found = trace_diff.first_difference(left, right)
        self.assertEqual((found['tick'], found['index'], found['fields'], found['right']), (11, 2, ['missing'], None))
        left, right = peer(), peer()
        right['entries'] = [row for row in right['entries'] if row['step'] != 11]
        found = trace_diff.first_difference(left, right)
        self.assertEqual((found['tick'], found['index'], found['fields']), (11, 0, ['missing']))

    def test_only_shared_complete_ticks_count(self):
        left, right = peer(ticks=3), peer(ticks=3)
        right['entries'][0]['state'][0] = 5
        right['complete_from_frame'] = 2
        self.assertIsNone(trace_diff.first_difference(left, right))
        longer = peer(ticks=5)
        self.assertIsNone(trace_diff.first_difference(longer, peer(ticks=3)))

    def test_worker_entries_compare_only_on_request(self):
        left, right = peer(), peer()
        left['entries'].append(entry(2, 11, 0, main=False, state=(1, 1, 1, 1)))
        right['entries'].append(entry(2, 11, 0, main=False, state=(2, 2, 2, 2)))
        self.assertIsNone(trace_diff.first_difference(left, right))
        found = trace_diff.first_difference(left, right, workers=True)
        self.assertEqual((found['thread'], found['tick'], found['fields']), ('worker', 11, ['state']))

    def test_rejects_other_files(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'other.json'
            path.write_text(json.dumps({'schema': 'other'}), encoding='utf-8')
            with self.assertRaises(ValueError):
                trace_diff.load(path)

    def test_command_line_exit_codes(self):
        with tempfile.TemporaryDirectory() as folder:
            left, right, broken = Path(folder) / 'left.json', Path(folder) / 'right.json', Path(folder) / 'broken.json'
            changed = peer()
            changed['entries'][1]['extra'] = 3
            left.write_text(json.dumps(peer()), encoding='utf-8')
            right.write_text(json.dumps(changed), encoding='utf-8')
            broken.write_text('{', encoding='utf-8')
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                self.assertEqual(trace_diff.main([str(left), str(left)]), 0)
                self.assertEqual(trace_diff.main([str(left), str(right)]), 1)
            self.assertIn('first difference: step 10 main draw 1: extra', output.getvalue())
            with contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(trace_diff.main([str(left), str(broken)]), 2)


if __name__ == '__main__':
    unittest.main()
