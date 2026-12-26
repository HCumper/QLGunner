"""Create the two player archives from the same, already tested QDOS job."""
import base64
import hashlib
import io
from pathlib import Path
import struct
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parent
DOCS = ROOT / "packaging"
DEST = ROOT / "release"
VERSION = "1.1"
PREFIX = f"Anti-Aircraft-Gunner-{VERSION}"


def document(name, windows=False):
    text = (DOCS / name).read_text(encoding="ascii").replace("@VERSION@", VERSION)
    return (text.replace("\n", "\r\n") if windows else text).encode("ascii")


def guide():
    text = (DOCS / "Guide.html").read_text(encoding="utf-8").replace("@VERSION@", VERSION)
    for scene in ("day", "night"):
        png = (DOCS / f"{scene}.png").read_bytes()
        text = text.replace(f"@{scene}@", "data:image/png;base64," + base64.b64encode(png).decode())
    return text.encode("utf-8")


def qdos_extra(name, size, metadata):
    # Info-ZIP QDOS02. Store the 64-byte QDOS directory entry in the
    # extra field. The QL file itself starts at the first instruction.
    encoded = name.encode("ascii")
    if len(encoded) > 36 or len(metadata) != 10:
        raise ValueError(f"Invalid QDOS file attributes for {name}")
    header = struct.pack(">I10sH36s12x", size, metadata, len(encoded), encoded)
    return struct.pack("<HH", 0xFB4A, 72) + b"QDOS02\0\0" + header


def archive(files, native=False):
    out = io.BytesIO()
    with ZipFile(out, "w") as dest:
        for name, (data, extra) in files.items():
            item = ZipInfo(name)  # Fixed timestamps keep repeated packages identical.
            item.create_system = 12 if native else 0
            item.create_version = 22 if native else 20
            item.external_attr = 0x20
            item.extra = extra
            dest.writestr(item, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(out) as check:
        if check.testzip() or check.namelist() != list(files):
            raise ValueError("ZIP verification failed")
        for name, (data, extra) in files.items():
            if check.read(name) != data or check.getinfo(name).extra != extra:
                raise ValueError(f"ZIP verification failed for {name}")
    return out.getvalue()


def packages():
    job = (ROOT / "gunner_exe").read_bytes()
    if (not job.startswith(b"]!QDOS File Header\0\x0f") or job[21:26] != b"\x01\0\0\x10\0"
            or job[36:60] != b"\x4a\xfb\0\x14Anti-Aircraft Gunner"):
        raise ValueError("Expected a QDOS Anti-Aircraft Gunner job with 4096 bytes of data space")
    native = {}
    for name, data, attributes in (
        ("gunner_exe", job[30:], job[20:30]),
        ("readme_txt", document("QL.txt"), bytes(10)),
        ("guide_txt", document("Guide.txt"), bytes(10)),
    ):
        native[name] = (data, qdos_extra(name, len(data), attributes))
    # Include only the known player files. Never glob the developer's
    # directory, which can also contain recordings, ROMs and save data.
    win = {
        "README.txt": document("Windows.txt", True),
        "Guide.html": guide(),
        "gunner.ini": document("portable.ini", True),
        "gunner_exe": job,
    }
    for name in ("Play.cmd", "Play-QemuLator.cmd", "build.py"):
        win[name] = (ROOT / name).read_bytes()
    return {
        f"{PREFIX}-QL.zip": archive(native, native=True),
        f"{PREFIX}-Windows.zip": archive({f"QLGunner/{k}": (v, b"") for k, v in win.items()}),
    }


def main():
    files = packages()
    DEST.mkdir(exist_ok=True)
    sums = "".join(f"{hashlib.sha256(data).hexdigest()}  {name}\n" for name, data in files.items())
    files["SHA256SUMS.txt"] = sums.encode("ascii")
    for name, data in files.items():
        path = DEST / name
        temp = path.with_suffix(path.suffix + ".part")
        temp.write_bytes(data)
        temp.replace(path)
        print(f"{path} ({len(data):,} bytes)")


if __name__ == "__main__":
    main()
