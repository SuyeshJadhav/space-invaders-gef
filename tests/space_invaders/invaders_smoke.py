"""Headless real-app probe for Space Invaders, in pool and heap mode.

The probe binary drives the real app with synthetic keys; this script only reads the
app's own log lines. Explicit checks plus sys.exit(1); no assert.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument('--probe', required=True)
parser.add_argument('--expect-missing-ui', action='store_true',
                    help='verify gameplay fallback with a probe built for a missing UI directory')
args = parser.parse_args()
# Check the source artwork independently of the path compiled into the probe.
shipped_ui = Path(__file__).resolve().parents[2] / 'assets' / 'space_invaders' / 'ui'
expected_ui = '0/16' if args.expect_missing_ui or not shipped_ui.exists() else '16/16'

out = Path('app-smoke-invaders')
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software',
           SDL_AUDIODRIVER='dummy')


def fail(detail):
    print(f'invaders_smoke FAILED: {detail}')
    sys.exit(1)


for mode, extra in (('pool', []), ('heap', ['--heap'])):
    log = out / f'{mode}.log'
    with log.open('w') as handle:
        child = subprocess.Popen([args.probe] + extra, env=env, stdout=handle,
                                 stderr=subprocess.STDOUT)
        try:
            code = child.wait(timeout=60)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait()
            fail(f'{mode}: no exit within 60 s, see {log}')
    text = log.read_text()
    if code != 0:
        fail(f'{mode}: exit code {code}, see {log}')
    for needle in (f'invaders: start mode={mode}', 'invaders: alien killed',
                   'invaders: smart bomb'):
        if needle not in text:
            fail(f'{mode}: log lacks "{needle}", see {log}')
    ui_prefix = 'invaders: ui loaded '
    ui_counts = [line.split(ui_prefix, 1)[1] for line in text.splitlines() if ui_prefix in line]
    if ui_counts != [expected_ui]:
        fail(f'{mode}: expected one "{ui_prefix}{expected_ui}" line, got {ui_counts}, see {log}')
    if '[error]' in text:
        fail(f'{mode}: [error] in log, see {log}')
    print(f'{mode}: ok ({log})')
sys.exit(0)
