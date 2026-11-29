"""Guards on the built Windows exes (run after `pixi run build`): pixi run test-build.

The 64-bit game (AmnesiaAMFP.exe) is installed with its DLLs in <game>/amfp_enhanced/bin, apart
from the original game's 32-bit DLLs of the same names. The root launcher (aamfp_enhanced.exe)
must import nothing but Windows system DLLs, so it can sit next to those 32-bit DLLs.
"""
import struct
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "windows" / "Game" / "src" / "Release"
GAME = OUT / "AmnesiaAMFP.exe"
LAUNCHER = OUT / "aamfp_enhanced.exe"

IMAGE_FILE_MACHINE_AMD64 = 0x8664
SYSTEM_DLLS = {"kernel32.dll", "user32.dll", "shell32.dll", "advapi32.dll", "ntdll.dll"}

pytestmark = pytest.mark.skipif(not GAME.exists(), reason="build the 64-bit exe first (pixi run build)")


def read(p: Path) -> bytes:
    return p.read_bytes()


def coff_machine(data: bytes) -> int:
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe:pe + 4] == b"PE\0\0"
    return struct.unpack_from("<H", data, pe + 4)[0]


def imported_dlls(data: bytes) -> set[str]:
    """Names in the import directory of a PE32+ image (enough for these checks)."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    dirs = opt + (112 if magic == 0x20B else 96)
    imp_rva = struct.unpack_from("<I", data, dirs + 8)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    sec = opt + struct.unpack_from("<H", data, pe + 20)[0]

    def off(rva: int) -> int:
        for i in range(nsec):
            h = sec + i * 40  # section header: VirtualSize @8, VirtualAddress @12, PointerToRawData @20
            vsize, va = struct.unpack_from("<II", data, h + 8)
            raw = struct.unpack_from("<I", data, h + 20)[0]
            if va <= rva < va + max(vsize, 1):
                return rva - va + raw
        raise ValueError(rva)

    names, p = set(), off(imp_rva)
    while True:
        name_rva = struct.unpack_from("<I", data, p + 12)[0]
        if name_rva == 0:
            return names
        q = off(name_rva)
        names.add(data[q:data.index(b"\0", q)].decode().lower())
        p += 20


def test_game_is_64bit():
    assert coff_machine(read(GAME)) == IMAGE_FILE_MACHINE_AMD64


def test_game_manifest_declares_per_monitor_dpi_awareness():
    data = read(GAME)
    assert b"PerMonitorV2" in data and b"dpiAwareness" in data


def test_game_has_the_icon():
    assert b"I\0C\0O\0N" in read(GAME) or b"\x00\x00\x01\x00" in read(GAME)


def test_launcher_is_64bit_and_needs_only_windows():
    data = read(LAUNCHER)
    assert coff_machine(data) == IMAGE_FILE_MACHINE_AMD64
    assert imported_dlls(data) <= SYSTEM_DLLS, imported_dlls(data)


def test_launcher_starts_the_game_in_bin():
    assert "amfp_enhanced\\bin\\AmnesiaAMFP.exe".encode("utf-16-le") in read(LAUNCHER)
