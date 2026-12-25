"""Build a separate simulator using SDK-generated display bindings and real machine code."""
import argparse
import subprocess
import sys
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--sdk', type=Path, required=True)
parser.add_argument('--machine', type=Path, required=True)
parser.add_argument('--out', type=Path, required=True)
parser.add_argument('--cxx', default='clang++')
args = parser.parse_args()
sdk, machine, out = args.sdk.resolve(), args.machine.resolve(), args.out.resolve()
out.mkdir(parents=True, exist_ok=False)
subprocess.run([sys.executable, str(sdk / 'sdk.py'), 'preview', '--machine', str(machine),
                '--out', str(out / 'preview'), '--cxx', args.cxx], cwd=sdk, check=True)
sys.path.insert(0, str(sdk))
from tooling.preview import FLAGS, MEMORY  # SDK's own WebAssembly compilation settings
exports = ['opxy_display_' + n for n in ('abi', 'state_bytes', 'input_bytes', 'frame_bytes',
           'state', 'input', 'frame', 'reset', 'render', 'valid')]
exports += ['sim_' + n for n in ('reset', 'parameter', 'page', 'note', 'tick', 'score', 'attempts', 'playing', 'destination', 'difficulty', 'octave')]
command = [args.cxx, *FLAGS, '-DOPXY_SDK_V2=1', *(f'-I{p}' for p in (sdk / 'sdk/include', sdk / 'sdk/platform/blackfin/freestanding',
           machine, out / 'preview')), Path(__file__).with_name('bridge.cpp'), out / 'preview/display_binding.cpp',
           sdk / 'sdk/platform/blackfin/memory.cpp', '-o', out / 'sim.wasm', '-Wl,--no-entry',
           '-Wl,-z,stack-size=16384', f'-Wl,--initial-memory={MEMORY}', f'-Wl,--max-memory={MEMORY}',
           *(f'-Wl,--export={e}' for e in exports)]
subprocess.run([str(x) for x in command], check=True)
print(f'Simulator built: {out}')
