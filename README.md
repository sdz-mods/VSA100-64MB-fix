# VSA-100 Windows 98 64 MB mapping fix

`vsa64fix.exe` patches the Windows 9x miniVDD framebuffer mapping used by
single-chip VSA-100 cards, including OEM PCI Voodoo4 cards modified to
64 MB of VRAM. It is an offline binary patcher,
not an installer, firmware flasher, or memory-size switch.

## Problem and fix

OEM PCI Voodoo4 cards modified to 64 MB can encounter a Windows 98 mapping
bug on some host systems. The miniVDD initially chooses a 128 MiB mapping
for a 64 MB card, then overwrites that choice with the strap-derived decode
size. If the framebuffer PCI aperture is 128 MiB but the strap-derived size
is 64 MiB, only the lower half is mapped correctly. Higher-resolution tiled
desktop accesses can then hit unmapped addresses or unrelated mappings.

Symptoms include white taskbar icons, Explorer faults, and failure to display
the desktop at higher resolutions. Whether the fault appears depends on the
host system; a card working on one machine does not rule out this driver bug.
This fix is not tied to a particular motherboard, firmware, or card vendor.

The patch keeps a 128 MiB CPU mapping for a single-chip 64 MB device. Other
valid memory sizes keep the original mapping logic, as do multi-chip cards,
including the existing divide-by-two operation. It changes neither VRAM size
nor PCI BAR allocation, timings, VBIOS, or firmware settings.

**Hardware prerequisite:** the framebuffer BAR must actually decode and have
resources reserved for 128 MiB. The offline patcher cannot check a card's live PCI configuration. Do not use this as a way
to extend a genuinely 64 MiB PCI resource into an adjacent device's address space.

A Voodoo5 with 64 MB total is not the same as a single-chip Voodoo4 with 64 MB.
This patch deliberately leaves the multi-chip path unchanged.

## Use

Run against the miniVDD in an **extracted driver package**, normally
`driver9x\3dfxvs.vxd`. Do not pass the installer EXE, ZIP, a display DLL, or an
NT/2000/XP SYS file.

Check without changing anything:

```bat
vsa64fix.exe --check 3dfxvs.vxd
```

Create a separate patched copy:

```bat
vsa64fix.exe 3dfxvs.vxd fixed.vxd
```

Or patch in place, retaining the original as `3dfxvs.vxd.bak`:

```bat
vsa64fix.exe 3dfxvs.vxd
```

Existing output and backup files are never overwritten. Already-patched files
are reported without changes. Unknown, ambiguous, malformed, or partially
patched files are rejected. There is no force switch.

Install the patched miniVDD as part of its matching driver package, preserving
its original filename. Do not mix it with another release's display DLLs.
Windows may restore an original copy from its installation cache. Reboot after
installing. The supplied utility does not edit the registry or install anything.

Rollback: restore the original `.bak` under its original filename. If replacing
an installed driver, do this from DOS or another suitable recovery environment,
then reboot. Retain the original package as well.

Experimental development patches predating this utility are not recognized as
its final patch format. Start from the original backup, rather than stacking
this patch on an earlier mapping experiment.

## Coverage and validation

The collected corpus contains 41 packages: six official releases from 1.00.01
through 1.04.01 beta; VIA and Voodoo5-6000 packages; x3dfx, Amigamerlin, Omega,
NuDriver5, WhiteTiger, Jofsh, Mikepedo, 3dHQ, Raziel Evolution, Voodoolizer,
and Wide Driver 1.1 through 1.6. One Amigamerlin package is configuration-only.

All 11 distinct miniVDD binaries in this corpus are supported. This includes
an unusually renamed `3dfxv3.vxd` containing the same validated VSA-100 code.
See [COMPATIBILITY.md](COMPATIBILITY.md) for per-package results and hashes.
This is not a claim that every unrecovered prototype or debug build is supported.
The NuDriver1/2/3/4 links consulted returned HTTP 404; these versions have not
been tested. A matching filename alone never establishes compatibility.

Offline verification performed:

- 3,465 x86-emulated cases comparing original and patched mapping decisions:
  five memory sizes, three chip counts, seven strap sizes, three decode sizes,
  across all 11 binaries. The device pointer and stack cleanup are checked.
- Original bypass entry at the end of the patched block preserved in all 11.
- Every unrelated LE relocation is identical before and after patching.
- Idempotence, check-only operation, no-overwrite behavior, backup contents,
  output length, and refusal of malformed files verified.
- Both patch orders with `VSA100-modefix` produce identical output on the six
  binaries that the existing modefix accepts as affected. Five others are
  rejected/not affected by that separate patcher, and are not claimed as tested
  combinations. The DVI shift patch targets NT drivers and is unrelated.

Hardware testing used a single-chip Voodoo4 modified to 64 MB. A development
implementation passed 1152x864x16 and 1920x1080 at 16/24/32 bpp, including a
full 128 MiB page-table verification. The packaged utility also ran successfully
under Windows 98, and its output booted to a 1920x1080x16 desktop with 64 MB
enabled. Other driver releases have **offline binary validation, not
installation/3D testing on physical cards**. Broader hardware testing remains
useful even though the fix contains no machine-specific checks.

## Implementation

The patcher recognizes the complete strap-read sequence, the adjacent VSA-100
PCI-device dispatch, the original mapping block and call setup, and the memory
probe's structure-field store. The block must be unique and in executable LE
pages. Early drivers use `MemSizeInMB` at +0xD0; later ones use +0xD4. The actual
device pointer comes from either `[ebp-8]` or `[ebp-0x20]`. EBX is a table index,
not a device pointer: using it as a new raw pointer was a rejected experiment.

The 35-byte replacement drops two stack arguments with two `pop ecx`
instructions, freeing one byte while preserving the original final
`mov edx,[ebp+local]` entry point. Pre-existing bypass branches still land on
that instruction. The subsequent original `lea ecx,[ebp-4]` overwrites ECX.
The valid single-chip 64 MB path selects `0x08000000`; the other paths retain
the strap size, including multi-chip halving.

The overwritten absolute operand also has an LE loader relocation. The utility
removes only that source, preserving other sources sharing its record. It
rebuilds the fixup page offsets, compacts the record stream, and clears the
unused trailing bytes. File length, object layout, page map, and other contents
stay unchanged. The completed image is revalidated before writing.

## Build

The supplied executable is a 32-bit Open Watcom build with a statically linked
C runtime and PE console subsystem version 4.0. No Python, VC runtime, or UCRT
is required to run it on Windows 98.

```bat
set WATCOM=C:\WATCOM
BUILD_WIN98.BAT
```

On current systems, `make` builds with a native C compiler; `make win98` uses
Open Watcom. The Python scripts are developer tests, not runtime dependencies:

```text
python -m pip install unicorn
python test_corpus.py path\to\driver-corpus
python test_modefix.py path\to\driver-corpus path\to\vsa100_modefix.exe
```

The corpus directory must contain the supplied `module-groups.json` and extracted
files. Tests write only temporary files and `patched-modules`/validation reports;
original downloaded packages and extracted drivers remain unchanged.

## Sources

- [3dfx Archive / FalconFly Voodoo4/5 archive](https://3dfxarchive.com/vsa100.htm)
- [NuAngel driver archive](https://nuangel.net/NuDrivers/)
- [Wide Driver releases](https://github.com/NejcDolicanin/3dfx_Wide_driver_98/releases)
- [VOGONS Voodoolizer 1.05.00](https://www.vogonsdrivers.com/getfile.php?fileid=1238&menustate=0)

Download URLs, package hashes, and failed links are recorded in
`driver-corpus.json`. Driver archives are retained separately in a separate
driver-corpus directory and are not bundled with this patcher's release ZIP.
