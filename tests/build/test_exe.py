"""Guards on the built game exe (run after `pixi run build`): pixi run test-build."""
import struct
import xml.etree.ElementTree as ET
from pathlib import Path

import pytest

EXE = Path(__file__).resolve().parents[2] / "Game" / "redist" / "aamfp.exe"
IMAGE_FILE_LARGE_ADDRESS_AWARE = 0x0020
IMAGE_FILE_MACHINE_I386 = 0x014C


@pytest.fixture(scope="module")
def exe_bytes():
    if not EXE.exists():
        pytest.fail(f"{EXE} missing: run `pixi run build` first")
    return EXE.read_bytes()


def coff_header(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe:pe + 4] == b"PE\0\0"
    machine, _sections, _time, _sym, _nsym, _opt, characteristics = struct.unpack_from(
        "<HHIIIHH", data, pe + 4)
    return machine, characteristics


def test_exe_is_32bit_x86(exe_bytes):
    machine, _ = coff_header(exe_bytes)
    assert machine == IMAGE_FILE_MACHINE_I386


def test_exe_is_large_address_aware(exe_bytes):
    # A 32-bit process gets 4 GB instead of 2 GB on 64-bit Windows (4K render targets, textures).
    _, characteristics = coff_header(exe_bytes)
    assert characteristics & IMAGE_FILE_LARGE_ADDRESS_AWARE


def embedded_manifest(data):
    start = data.find(b"<assembly")
    end = data.find(b"</assembly>", start)
    assert start >= 0 and end > start, "no embedded application manifest"
    return ET.fromstring(data[start:end + len(b"</assembly>")])


def manifest_setting(root, name):
    for el in root.iter():
        if el.tag.rsplit("}", 1)[-1] == name:
            return (el.text or "").strip()
    return None


def test_exe_manifest_declares_per_monitor_dpi_awareness(exe_bytes):
    # Without it Windows bitmap-stretches the window at 125-200% display scaling.
    root = embedded_manifest(exe_bytes)
    assert manifest_setting(root, "dpiAware") == "true/pm"
    awareness = manifest_setting(root, "dpiAwareness") or ""
    assert awareness.split(",")[0].strip() == "PerMonitorV2"
