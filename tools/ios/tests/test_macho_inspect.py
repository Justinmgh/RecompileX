import pathlib
import struct
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from macho_inspect import MachOError, _PLATFORMS, _trie_exports, inspect


def fixture(platform=2, cpu=0x0100000c, corrupt=False, duplicate_platform=False, dependency="@rpath/libc.prx", install="@rpath/test.dylib", symbol="_test", symbols=None, minimum=(18 << 16), sdk=((26 << 16) | (6 << 8))):
    names = [symbol] if symbols is None else list(symbols)
    strings = b"\0" + install.encode() + b"\0@rpath/libc.prx\0" + b"\0".join(name.encode() for name in names) + b"\0"
    symbol_offsets = [strings.index(name.encode()) for name in names]
    def dylib(cmd, value):
        encoded = value.encode() + b"\0"
        size = (24 + len(encoded) + 3) & ~3
        return struct.pack("<IIIIII", cmd, size, 24, 0, 0, 0) + encoded + b"\0" * (size - 24 - len(encoded))
    commands = [struct.pack("<IIIIII", 0x32, 24, platform, minimum, sdk, 0), dylib(0xd, install), dylib(0xc, dependency)]
    if duplicate_platform:
        commands.append(struct.pack("<IIIIII", 0x32, 24, platform, minimum, sdk, 0))
    symoff = 32 + sum(map(len, commands)) + 24
    stroff = symoff + 16 * len(names)
    commands.append(struct.pack("<IIIIII", 2, 24, symoff, len(names), stroff, len(strings)))
    header = struct.pack("<IiiIIIII", 0xfeedfacf, cpu, 0, 6, len(commands), sum(map(len, commands)) + (1 if corrupt else 0), 0, 0)
    symbols_table = b"".join(struct.pack("<IBBHQ", offset, 0x0f, 1, 0, index + 1) for index, offset in enumerate(symbol_offsets))
    return header + b"".join(commands) + symbols_table + strings


valid = inspect(fixture())[0]
assert valid == {"architecture": "arm64", "platform": "IOS", "minimum_os": "18.0", "sdk_version": "26.6", "install_name": "@rpath/test.dylib", "dependencies": ["@rpath/libc.prx"], "exports": ["_test"]}
for bad in (b"", b"not Mach-O", fixture(platform=3), fixture(platform=14), fixture(cpu=0x01000007), fixture(corrupt=True), fixture(duplicate_platform=True)):
    try:
        value = inspect(bad)
        if value[0]["platform"] != "IOS" or value[0]["architecture"] != "arm64":
            continue
    except MachOError:
        continue
    raise AssertionError("malformed or incompatible Mach-O accepted")
assert _PLATFORMS[3] == "TVOS" and _PLATFORMS[4] == "WATCHOS" and _PLATFORMS[11] == "VISIONOS"
trie = b"\0\1_trie\0\x09\x02\0\0\0"
assert _trie_exports(trie, 0, len(trie)) == {"_trie"}
try:
    _trie_exports(b"\0\1x\0\0", 0, 5)
except MachOError:
    pass
else:
    raise AssertionError("cyclic export trie was accepted")
if len(sys.argv) > 1:
    real_bytes = pathlib.Path(sys.argv[1]).read_bytes()
    real = inspect(real_bytes)
    assert len(real) == 1 and real[0]["architecture"] == "arm64" and real[0]["platform"] == "IOS"
    assert real[0]["minimum_os"] == "18.0" and real[0]["sdk_version"] == "26.5"
    assert real[0]["install_name"] == "@rpath/libSceAgcDriver.prx" and len(real[0]["exports"]) > 1000
    print(f"real Mach-O fixture passed: {len(real[0]['dependencies'])} dependencies, {len(real[0]['exports'])} exports")
    stripped = bytearray(real_bytes)
    header = struct.unpack_from("<IiiIIIII", stripped)
    command_count = header[4]
    cursor = 32
    found_symtab = False
    for _ in range(command_count):
        command, size = struct.unpack_from("<II", stripped, cursor)
        if command == 2:
            struct.pack_into("<I", stripped, cursor + 12, 0)
            found_symtab = True
        cursor += size
    assert found_symtab
    stripped_result = inspect(stripped)[0]
    assert stripped_result["exports"] and len(stripped_result["exports"]) == len(real[0]["exports"])
    print(f"stripped real Mach-O export trie passed: {len(stripped_result['exports'])} exports")
    fallback = bytearray(real_bytes)
    cursor = 32
    for _ in range(command_count):
        command, size = struct.unpack_from("<II", fallback, cursor)
        if command == 0x80000033:
            struct.pack_into("<I", fallback, cursor + 12, 0)
        cursor += size
    fallback_result = inspect(fallback)[0]
    assert fallback_result["exports"] and fallback_result["exports"] != real[0]["exports"]
    print(f"symbol-table export fallback passed: {len(fallback_result['exports'])} exports")
print("Mach-O inspection fixtures passed: metadata, malformed load commands, architecture and platform rejection")
