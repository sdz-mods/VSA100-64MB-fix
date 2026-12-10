"""Verify that the mapping patch and existing modefix commute on the corpus."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

p = argparse.ArgumentParser()
p.add_argument('corpus', type=Path)
p.add_argument('modefix', type=Path)
a = p.parse_args()
root = a.corpus.resolve()
modefix = a.modefix.resolve()
fix = Path(__file__).with_name('vsa64fix.exe').resolve()
count = 0
skipped = 0


def run(exe, *arguments):
    result = subprocess.run([str(exe), *map(str, arguments)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


with tempfile.TemporaryDirectory() as directory:
    directory = Path(directory)
    for digest, group in json.loads((root / 'module-groups.json').read_text()).items():
        if group['size'] < 100000:
            continue
        source = root / group['files'][0]
        probe = subprocess.run([str(modefix), '--force', '--check', str(source)],
                               capture_output=True, text=True)
        if probe.returncode:
            print('SKIP:', digest[:12], (probe.stderr + probe.stdout).splitlines()[0])
            skipped += 1
            continue
        first = directory / (digest + '-mode.vxd')
        second = directory / (digest + '-map.vxd')
        ab = directory / (digest + '-ab.vxd')
        ba = directory / (digest + '-ba.vxd')
        run(modefix, "--force", source, first)
        if not first.exists():
            first.write_bytes(source.read_bytes())
        run(fix, first, ab)
        run(fix, source, second)
        run(modefix, "--force", second, ba)
        if not ba.exists():
            ba.write_bytes(second.read_bytes())
        assert ab.read_bytes() == ba.read_bytes()
        count += 1
print('PASS: identical output in both patch orders for', count, 'distinct binaries')

print('Skipped:', skipped, 'binaries not accepted/affected by the existing modefix')
