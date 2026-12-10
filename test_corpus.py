"""Offline corpus and x86 tests. Requires Python 3 and Unicorn, not the laptop."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_EDX, UC_X86_REG_ESP,
)


def u32(blob, at):
    return struct.unpack_from('<I', blob, at)[0]


def relocations(blob):
    """Independent decoder: compare every relocation before and after patching."""
    h = u32(blob, 0x3c)
    pages = u32(blob, h + 0x14)
    size = u32(blob, h + 0x28)
    table = h + u32(blob, h + 0x68)
    records = h + u32(blob, h + 0x6c)
    mapping = h + u32(blob, h + 0x48)
    data = u32(blob, h + 0x80)
    result = []
    for page in range(pages):
        at = records + u32(blob, table + page * 4)
        end = records + u32(blob, table + page * 4 + 4)
        physical = int.from_bytes(blob[mapping + page * 4:mapping + page * 4 + 3], 'big')
        while at < end:
            st, flags = blob[at:at + 2]
            at += 2
            if st & 32:
                count = blob[at]
                at += 1
                sources = None
            else:
                count = 1
                sources = [struct.unpack_from('<h', blob, at)[0]]
                at += 2
            width = 2 if flags & 64 else 1
            obj = int.from_bytes(blob[at:at + width], 'little')
            at += width
            width = 0 if st & 15 == 2 else (4 if flags & 16 else 2)
            target = int.from_bytes(blob[at:at + width], 'little')
            at += width
            width = (4 if flags & 32 else 2) if flags & 4 else 0
            additive = int.from_bytes(blob[at:at + width], 'little')
            at += width
            if sources is None:
                sources = struct.unpack_from('<' + 'h' * count, blob, at)
                at += count * 2
            for source in sources:
                result.append((data + (physical - 1) * size + source,
                               st & 15, flags, obj, target, additive))
        assert at == end
    return sorted(result)


def emulate(code, memory_field, local, ram, chips, strap, decode, bypass=False):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    for address in (0, 0x40000, 0x100000, 0x200000):
        cpu.mem_map(address, 4096)
    def put(address, value):
        cpu.mem_write(address, struct.pack('<I', value))
    cpu.mem_write(0x40000, code)
    put(4, decode)
    put(0x100100 - 0x2c, chips)
    put(0x100100 + local - 256, 0x200000)
    put(0x1000fc, 0x12345678)
    put(0x200000 + memory_field, ram)
    cpu.reg_write(UC_X86_REG_EAX, strap)
    cpu.reg_write(UC_X86_REG_EBP, 0x100100)
    cpu.reg_write(UC_X86_REG_EBX, 0)  # index, NOT the device pointer
    cpu.reg_write(UC_X86_REG_EDX, 0xdeadbeef)
    cpu.reg_write(UC_X86_REG_ESP, 0x100800)
    cpu.emu_start(0x40000 + (32 if bypass else 0), 0x40023, count=40)
    assert cpu.reg_read(UC_X86_REG_EDX) == 0x200000
    assert cpu.reg_read(UC_X86_REG_ESP) == 0x100800 + (0 if bypass else 8)
    return struct.unpack('<I', cpu.mem_read(0x1000fc, 4))[0]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('corpus', type=Path)
    parser.add_argument('--exe', type=Path, default=Path(__file__).with_name('vsa64fix.exe'))
    args = parser.parse_args()
    root = args.corpus.resolve()
    exe = str(args.exe.resolve())
    output = root / 'patched-modules'
    output.mkdir(exist_ok=True)
    groups = json.loads((root / 'module-groups.json').read_text())
    results = []
    cases = 0
    def run(*arguments, success=True):
        p = subprocess.run([exe, *map(str, arguments)], capture_output=True, text=True)
        assert (p.returncode == 0) == success, p.stdout + p.stderr
        return p.stdout + p.stderr
    with tempfile.TemporaryDirectory() as temporary:
        temporary = Path(temporary)
        for digest, group in groups.items():
            if group['size'] < 100000:
                continue
            source = root / group['files'][0]
            original = source.read_bytes()
            assert hashlib.sha256(original).hexdigest() == digest
            text = run('--check', source)
            assert source.read_bytes() == original
            at = original.index(bytes.fromhex('c1e90483e10f51e8')) + 12
            target = temporary / (digest + '.vxd')
            run(source, target)
            patched = target.read_bytes()
            assert len(patched) == len(original)
            assert 'Already patched' in run('--check', target)
            run(target)
            assert target.read_bytes() == patched
            assert not Path(str(target) + '.bak').exists()
            run(source, target, success=False)  # refuse overwriting an output
            old_refs = relocations(original)
            new_refs = relocations(patched)
            removed = [r for r in old_refs if r[0] == at + 2]
            assert len(removed) == 1
            assert new_refs == [r for r in old_refs if r[0] != at + 2]
            h = u32(original, 0x3c)
            table = h + u32(original, h + 0x68)
            records = h + u32(original, h + 0x6c)
            records_end = records + u32(original, table + u32(original, h + 0x14) * 4)
            allowed = set(range(at, at + 35)) | set(range(table, records_end))
            assert all(i in allowed for i, (a, b) in enumerate(zip(original, patched)) if a != b)
            field = u32(original, at - 214)
            local = original[at + 34]
            for ram in (4, 8, 16, 32, 64):
                for chips in (1, 2, 4):
                    for strap in (4, 8, 16, 32, 64, 128, 256):
                        for decode in (32, 64, 128):
                            old = emulate(original[at:at + 35], field, local,
                                          ram, chips, strap << 20, decode << 20)
                            new = emulate(patched[at:at + 35], field, local,
                                          ram, chips, strap << 20, decode << 20)
                            assert new == ((128 << 20) if ram == 64 and chips == 1 else old)
                            cases += 1
            assert emulate(patched[at:at + 35], field, local, 64, 1, 0, 0, True) == 0x12345678
            # Malformed code, file format, and relocation table must not be written.
            mutations = [original[:40], b'not a driver', original[:at + 10]]
            bad = bytearray(original)
            bad[at + 1] ^= 1
            mutations.append(bad)
            bad = bytearray(original)
            struct.pack_into('<I', bad, table + 4, 0xffffffff)
            mutations.append(bad)
            for index, bad in enumerate(mutations):
                path = temporary / f'bad{index}.vxd'
                path.write_bytes(bad)
                run(path, success=False)
                assert path.read_bytes() == bad
                assert not Path(str(path) + '.bak').exists()
            path = temporary / 'inplace.vxd'
            path.write_bytes(original)
            run(path)
            assert path.read_bytes() == patched
            backup = Path(str(path) + '.bak')
            assert backup.read_bytes() == original
            path.write_bytes(original)
            run(path, success=False)
            assert path.read_bytes() == original and backup.read_bytes() == original
            path.unlink()
            backup.unlink()
            pending = Path(str(path) + '.64tmp')
            if pending.exists():
                pending.unlink()
            (output / (digest + '.vxd')).write_bytes(patched)
            results.append({'sha256_original': digest,
                            'sha256_patched': hashlib.sha256(patched).hexdigest(),
                            'offset': hex(at), 'memory_field': hex(field),
                            'device_local': hex(local), 'files': group['files'],
                            'result': 'PASS'})
            print(digest[:12], 'PASS', len(group['files']), 'package modules', flush=True)
    report = {'distinct_binaries': len(results), 'emulation_cases': cases,
              'bypass_cases': len(results), 'results': results}
    (root / 'patch-validation.json').write_text(json.dumps(report, indent=2))
    print('PASS:', len(results), 'binaries;', cases, 'emulated mapping cases')


if __name__ == '__main__':
    main()
