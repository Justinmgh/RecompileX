import hashlib
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def require(condition, field):
    if not condition:
        raise ValueError(field)


def inspect_image(data, generated=False):
    magic, cpu, _, kind, count, size = struct.unpack_from("<6I", data)
    require((magic, cpu, kind) == (0xfeedfacf, 0x100000c, 6), "thin ARM64 dylib")
    commands = {}
    segments = {}
    pos = 32
    for _ in range(count):
        cmd, length = struct.unpack_from("<II", data, pos)
        require(length >= 8 and length % 8 == 0 and pos + length <= 32 + size, "command extent")
        commands[cmd] = data[pos:pos + length]
        if cmd == 0x19:
            name, addr, vm, start, extent, _, prot = struct.unpack_from("<16s4QII", data, pos + 8)
            require(start + extent <= len(data) and extent <= vm, "segment extent")
            segments[name.rstrip(b"\0")] = (addr, vm, start, extent, prot)
        pos += length
    require(pos == 32 + size, "command count")
    _, _, base, text, _ = segments[b"__TEXT"]
    _, _, link, extent, _ = segments[b"__LINKEDIT"]
    off, reserved = struct.unpack_from("<II", commands[0x1d], 8)
    require(link <= off and off % 16 == 0 and off + reserved == link + extent == len(data), "signature extent")
    sig = data[off:]
    magic, used, slots = struct.unpack_from(">III", sig)
    require(magic == 0xfade0cc0 and used <= reserved and not any(sig[used:]), "SuperBlob")
    blobs = {}
    ranges = []
    for i in range(slots):
        tag, start = struct.unpack_from(">II", sig, 12 + i * 8)
        length, = struct.unpack_from(">I", sig, start + 4)
        require(tag not in blobs and start >= 12 + 8 * slots and length >= 8 and start + length <= used, "slot bounds")
        require(all(start >= b or start + length <= a for a, b in ranges), "overlapping slots")
        ranges.append((start, start + length))
        blobs[tag] = sig[start:start + length]
    cd = blobs[0]
    magic, length, version, flags, hashes, ident, special, pages, limit, width, algo, platform, shift = struct.unpack_from(">9I4B", cd)
    require(magic == 0xfade0c02 and version >= 0x20400 and (width, algo) == (32, 2), "SHA-256 CodeDirectory")
    require(shift in (12, 14) and limit == off and pages == (limit + (1 << shift) - 1) >> shift, "code coverage")
    require(88 <= ident < hashes - special * width and hashes + pages * width <= length, "slot offsets")
    name = cd[ident:cd.index(0, ident, hashes - special * width)]
    exec_base, exec_size, exec_flags = struct.unpack_from(">3Q", cd, 64)
    require((exec_base, exec_size, exec_flags) == (base, text, 0), "executable segment")
    for i in range(pages):
        digest = hashlib.sha256(data[i << shift:min((i + 1) << shift, limit)]).digest()
        require(cd[hashes + i * width:hashes + (i + 1) * width] == digest, f"page {i}")
    for tag, blob in blobs.items():
        if 0 < tag <= special:
            start = hashes - tag * width
            require(cd[start:start + width] == hashlib.sha256(blob).digest(), f"special slot {tag}")
    if generated:
        require(segments == {b"__TEXT": (0, 32768, 0, 32768, 5),
                             b"__LINKEDIT": (32768, 16384, 32768, 624, 1)}, "probe segments")
        require(struct.unpack_from("<4I", commands[0x32], 8) == (2, 18 << 16, 18 << 16, 0), "iOS version")
        require((off, reserved, used, length) == (0x8070, 512, 504, 448), "probe lengths")
        require((version, flags, platform, shift, name) == (0x20400, 0x20002, 0, 12, b"RxProbe"), "probe profile")
        require((ident, special, hashes, pages) == (88, 2, 160, 9) and not any(cd[40:64]), "probe fields")
        require(set(blobs) == {0, 2, 65536} and not any(cd[hashes - 32:hashes]), "probe slots")
        require(blobs[2] == struct.pack(">III", 0xfade0c01, 12, 0), "requirements")
        require(blobs[65536] == struct.pack(">II", 0xfade0b01, 8), "empty CMS wrapper")
    print(f"{name!r} signature {off:#x}+{reserved:#x}, used {used}, CD {version:#x}/{length}, "
          f"flags {flags:#x}, SHA-256 {pages} x {1 << shift}, CMS {len(blobs.get(65536, b'')) - 8 if 65536 in blobs else 0}")


def test_probe(host):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "probe.dylib"
        subprocess.run([host, path], check=True)
        data = path.read_bytes()
        inspect_image(data, True)
        subprocess.run([host, "--check", path], check=True)
        require(subprocess.check_output([host, "--interpret", path]) == b"42\n", "interpreted result")
        for value in (0, 1, 32767, 32768, 65535):
            sample = bytearray(data)
            struct.pack_into("<I", sample, 0x4000, 0x52800000 | value << 5)
            path.write_bytes(sample)
            require(int(subprocess.check_output([host, "--interpret", path])) == value, "MOVZ immediate")
        for sample in (data[:0x4007], data[:0x4000] + bytes(8), data[:0x4004] + bytes(4)):
            path.write_bytes(sample)
            require(subprocess.run([host, "--interpret", path]).returncode == 1, "unsupported instruction")
        for offset in (20, 0x4000, 0x806f, 0x8070, 0x8070 + 19, 0x8070 + 36 + 15,
                       0x8070 + 36 + 19, 0x8070 + 36 + 35, 0x8070 + 36 + 39, 0x8070 + 36 + 96,
                       0x8070 + 36 + 76, 0x8070 + 36 + 160, 0x8070 + 503, len(data) - 1):
            corrupt = bytearray(data)
            corrupt[offset] ^= 1
            path.write_bytes(corrupt)
            result = subprocess.run([host, "--check", path])
            require(result.returncode == 1, f"expected rejection at {offset:#x}")


if __name__ == "__main__":
    if sys.argv[1] == "--reference":
        for filename in sys.argv[2:]:
            inspect_image(Path(filename).read_bytes())
    else:
        test_probe(sys.argv[1])
