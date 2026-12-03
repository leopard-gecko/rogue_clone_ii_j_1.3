"""Check the exact files in the Windows distribution against the source tree."""
from pathlib import Path, PurePosixPath
import sys
import struct
import zipfile


# Verify that the PE resource tree contains the exact icon images from the ICO.
def check_icon(exe, ico):
    def u16(data, offset):
        return struct.unpack_from("<H", data, offset)[0]

    def u32(data, offset):
        return struct.unpack_from("<I", data, offset)[0]

    pe = u32(exe, 0x3c)
    assert exe[pe:pe + 4] == b"PE\0\0"
    count = u16(exe, pe + 6)
    opt = pe + 24
    assert u16(exe, opt) == 0x20b, "Expected PE32+"
    resource_rva = u32(exe, opt + 112 + 2 * 8)
    section_table = opt + u16(exe, pe + 20)

    def file_offset(rva):
        for i in range(count):
            sec = section_table + i * 40
            va, raw_size, raw_ptr = struct.unpack_from("<III", exe, sec + 12)
            if va <= rva < va + raw_size:
                return raw_ptr + rva - va
        raise AssertionError("Resource RVA not mapped")

    base = file_offset(resource_rva)

    def entries(relative):
        pos = base + relative
        n = u16(exe, pos + 12) + u16(exe, pos + 14)
        return dict(struct.unpack_from("<II", exe, pos + 16 + 8 * i) for i in range(n))

    def directory(value):
        assert value & 0x80000000
        return entries(value & 0x7fffffff)

    def resource(type_id, name_id):
        languages = directory(directory(entries(0)[type_id])[name_id])
        leaf = next(iter(languages.values()))
        assert not leaf & 0x80000000
        rva, size = struct.unpack_from("<II", exe, base + leaf)
        pos = file_offset(rva)
        return exe[pos:pos + size]

    reserved, kind, images = struct.unpack_from("<HHH", ico)
    group = resource(14, 1)  # RT_GROUP_ICON, ID 1
    assert (reserved, kind) == (0, 1)
    assert struct.unpack_from("<HHH", group) == (0, 1, images)
    for i in range(images):
        entry = 6 + i * 16
        group_entry = 6 + i * 14
        size, offset = struct.unpack_from("<II", ico, entry + 8)
        assert ico[entry:entry + 4] == group[group_entry:group_entry + 4]
        assert size == u32(group, group_entry + 8)
        icon_id = u16(group, group_entry + 12)
        assert resource(3, icon_id) == ico[offset:offset + size], "Icon image mismatch"

root = Path(__file__).resolve().parents[2]
folder = PurePosixPath("Rogue Clone II Japanese Edition")
originals = {p.relative_to(root).as_posix() for p in (root / "original-docs").rglob("*") if p.is_file()}
expected = originals | {"rogue-c2.exe", "rogue-c2-en.exe", "rogue-c2-original.exe",
                        "README_Windows_ja.txt", "README_Windows_en.txt", "LICENSE.txt", "ROGUE.txt"}
with zipfile.ZipFile(sys.argv[1]) as archive:
    assert archive.testzip() is None, "CRC check failed"
    names = [entry.filename for entry in archive.infolist() if not entry.is_dir()]
    wanted = {str(folder / p) for p in expected}
    assert len(names) == len(set(names)), "Duplicate ZIP entries"
    assert set(names) == wanted, (wanted - set(names), set(names) - wanted)
    for name in originals | {"LICENSE.txt", "ROGUE.txt"}:
        assert archive.read(str(folder / name)) == (root / name).read_bytes(), name
    for lang in ("ja", "en"):
        data = archive.read(str(folder / f"README_Windows_{lang}.txt"))
        assert data.decode("utf-8").strip(), "Empty README"
        assert b"\n" not in data.replace(b"\r\n", b""), "Expected CRLF"
    for name in ("rogue-c2.exe", "rogue-c2-en.exe", "rogue-c2-original.exe"):
        exe = archive.read(str(folder / name))
        assert exe.startswith(b"MZ"), name
        check_icon(exe, (root / "rogue-c2.ico").read_bytes())
print(f"PASS: {len(expected)} files, CRC, original documents, UTF-8 README and EXE icons")
