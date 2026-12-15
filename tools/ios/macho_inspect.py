import struct


class MachOError(ValueError):
    pass


_PLATFORMS = {2: "IOS", 6: "MACCATALYST", 7: "IOS_SIMULATOR", 8: "TVOS_SIMULATOR", 9: "WATCHOS_SIMULATOR", 11: "TVOS", 12: "WATCHOS", 13: "BRIDGEOS", 14: "MACOS", 15: "VISIONOS", 16: "VISIONOS_SIMULATOR"}
_CPU = {0x0100000C: "arm64", 0x01000007: "x86_64", 12: "arm", 7: "i386"}
_LC_REQ_DYLD = 0x80000000


def _version(value):
    parts = [value >> 16, (value >> 8) & 255, value & 255]
    if parts[2] == 0:
        parts.pop()
    return ".".join(map(str, parts))


def _cstring(data, offset, end):
    if offset < 0 or offset >= end:
        raise MachOError("Mach-O string offset is outside its load command")
    stop = data.find(b"\0", offset, end)
    if stop < 0:
        raise MachOError("unterminated Mach-O string")
    try:
        return data[offset:stop].decode("utf-8")
    except UnicodeDecodeError as exc:
        raise MachOError("invalid UTF-8 in Mach-O string") from exc


def _thin(data):
    if len(data) < 32:
        raise MachOError("truncated Mach-O header")
    magic = data[:4]
    formats = {b"\xcf\xfa\xed\xfe": ("<", 64), b"\xfe\xed\xfa\xcf": (">", 64), b"\xce\xfa\xed\xfe": ("<", 32), b"\xfe\xed\xfa\xce": (">", 32)}
    if magic not in formats:
        raise MachOError("unsupported or malformed Mach-O magic")
    endian, bits = formats[magic]
    header_size = 32 if bits == 64 else 28
    if len(data) < header_size:
        raise MachOError("truncated Mach-O header")
    cpu, subtype, filetype, ncmds, sizeofcmds, flags = struct.unpack_from(endian + "IIIIII", data, 4)
    if ncmds > 65535 or sizeofcmds > len(data) - header_size:
        raise MachOError("invalid Mach-O load command table size")
    cursor, limit = header_size, header_size + sizeofcmds
    install, deps, platform, minos, sdk = None, [], None, None, None
    symtab = None
    for _ in range(ncmds):
        if cursor + 8 > limit:
            raise MachOError("truncated Mach-O load command")
        command, size = struct.unpack_from(endian + "II", data, cursor)
        if size < 8 or cursor + size > limit:
            raise MachOError("invalid Mach-O load command size")
        base_command = command & 0x7fffffff
        if base_command in (0xd, 0xc, 0x18, 0x1f, 0x23):
            if size < 24:
                raise MachOError("truncated dylib load command")
            name_offset = struct.unpack_from(endian + "I", data, cursor + 8)[0]
            name = _cstring(data, cursor + name_offset, cursor + size)
            if base_command == 0xd:
                if install is not None:
                    raise MachOError("multiple Mach-O install names")
                install = name
            else:
                deps.append(name)
        elif command == 0x32:
            if size < 24:
                raise MachOError("truncated LC_BUILD_VERSION")
            plat, minv, sdkv, ntools = struct.unpack_from(endian + "IIII", data, cursor + 8)
            if size < 24 + ntools * 8:
                raise MachOError("truncated LC_BUILD_VERSION tools")
            platform, minos, sdk = _PLATFORMS.get(plat, f"UNKNOWN_{plat}"), _version(minv), _version(sdkv)
        elif command in (0x24, 0x25, 0x2f, 0x30):
            if size < 16:
                raise MachOError("truncated legacy version command")
            version, sdkv = struct.unpack_from(endian + "II", data, cursor + 8)
            platform = {0x24: "MACOS", 0x25: "IOS", 0x2f: "TVOS", 0x30: "WATCHOS"}[command]
            minos, sdk = _version(version), _version(sdkv)
        elif command == 2:
            if size < 24:
                raise MachOError("truncated LC_SYMTAB")
            symtab = struct.unpack_from(endian + "IIII", data, cursor + 8)
        cursor += size
    if cursor != limit:
        raise MachOError("load command table size does not match its commands")
    exports = []
    if symtab:
        symoff, nsyms, stroff, strsize = symtab
        entry_size = 16 if bits == 64 else 12
        if nsyms > 10_000_000 or symoff > len(data) or nsyms * entry_size > len(data) - symoff or stroff > len(data) or strsize > len(data) - stroff:
            raise MachOError("invalid Mach-O symbol table bounds")
        for index in range(nsyms):
            pos = symoff + index * entry_size
            if bits == 64:
                strx, n_type, n_sect, n_desc, value = struct.unpack_from(endian + "IbbHQ", data, pos)
            else:
                strx, n_type, n_sect, n_desc, value = struct.unpack_from(endian + "IBBHI", data, pos)
            if n_type & 1 and n_type & 0x0e != 0 and not n_desc & 0x10 and strx:
                if strx >= strsize:
                    raise MachOError("symbol string index outside Mach-O string table")
                exports.append(_cstring(data, stroff + strx, stroff + strsize))
    return {"architecture": _CPU.get(cpu, f"cpu_{cpu}"), "platform": platform, "minimum_os": minos, "sdk_version": sdk, "install_name": install, "dependencies": sorted(set(deps)), "exports": sorted(set(exports))}


def inspect(data):
    if data[:4] in (b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf", b"\xbe\xba\xfe\xca", b"\xbf\xba\xfe\xca"):
        endian = ">" if data[:4] in (b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf") else "<"
        is64 = data[:4] in (b"\xca\xfe\xba\xbf", b"\xbf\xba\xfe\xca")
        if len(data) < 8:
            raise MachOError("truncated universal Mach-O header")
        count = struct.unpack_from(endian + "I", data, 4)[0]
        entry_size = 32 if is64 else 20
        if not count or count > 64 or 8 + count * entry_size > len(data):
            raise MachOError("invalid universal Mach-O architecture table")
        slices, architectures = [], set()
        for i in range(count):
            pos = 8 + i * entry_size
            if is64:
                cpu, sub, offset, size, align, reserved = struct.unpack_from(endian + "IIQQII", data, pos)
            else:
                cpu, sub, offset, size, align = struct.unpack_from(endian + "IIIII", data, pos)
            if not size or offset > len(data) or size > len(data) - offset:
                raise MachOError("universal Mach-O slice outside file")
            item = _thin(data[offset:offset + size])
            if item["architecture"] != _CPU.get(cpu):
                raise MachOError("universal Mach-O architecture table disagrees with slice")
            if item["architecture"] in architectures:
                raise MachOError("duplicate universal Mach-O architecture")
            architectures.add(item["architecture"])
            slices.append(item)
        return slices
    return [_thin(data)]
