import pathlib
import struct
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from macho_inspect import MachOError, inspect


def fixture(platform=2, cpu=0x0100000c, corrupt=False, dependency="@rpath/libc.prx", install="@rpath/test.dylib", symbol="_test"):
    strings = b"\0" + install.encode() + b"\0@rpath/libc.prx\0" + symbol.encode() + b"\0"
    sym = strings.index(symbol.encode())
    def dylib(cmd, value):
        encoded = value.encode() + b"\0"
        size = (24 + len(encoded) + 3) & ~3
        return struct.pack("<IIIIII", cmd, size, 24, 0, 0, 0) + encoded + b"\0" * (size - 24 - len(encoded))
    commands = [struct.pack("<IIIIII", 0x32, 24, platform, 18 << 16, (26 << 16) | 6 << 8, 0), dylib(0xd, install), dylib(0xc, dependency)]
    symoff = 32 + sum(map(len, commands)) + 24
    stroff = symoff + 16
    commands.append(struct.pack("<IIIIII", 2, 24, symoff, 1, stroff, len(strings)))
    header = struct.pack("<IiiIIIII", 0xfeedfacf, cpu, 0, 6, len(commands), sum(map(len, commands)) + (1 if corrupt else 0), 0, 0)
    return header + b"".join(commands) + struct.pack("<IBBHQ", sym, 0x0f, 1, 0, 1) + strings


valid = inspect(fixture())[0]
assert valid == {"architecture": "arm64", "platform": "IOS", "minimum_os": "18.0", "sdk_version": "26.6", "install_name": "@rpath/test.dylib", "dependencies": ["@rpath/libc.prx"], "exports": ["_test"]}
for bad in (b"", b"not Mach-O", fixture(platform=14), fixture(cpu=0x01000007), fixture(corrupt=True)):
    try:
        value = inspect(bad)
        if value[0]["platform"] != "IOS" or value[0]["architecture"] != "arm64":
            continue
    except MachOError:
        continue
    raise AssertionError("malformed or incompatible Mach-O accepted")
print("Mach-O inspection fixtures passed: metadata, malformed load commands, architecture and platform rejection")
