import struct


class MachOError(ValueError):
    pass


_PLATFORMS = {1: "MACOS", 2: "IOS", 3: "TVOS", 4: "WATCHOS", 5: "BRIDGEOS", 6: "MACCATALYST", 7: "IOS_SIMULATOR", 8: "TVOS_SIMULATOR", 9: "WATCHOS_SIMULATOR", 10: "DRIVERKIT", 11: "VISIONOS", 12: "VISIONOS_SIMULATOR"}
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


def _uleb(data, cursor, end):
    value = shift = 0
    while cursor < end and shift <= 63:
        byte = data[cursor]
        cursor += 1
        value |= (byte & 0x7f) << shift
        if byte < 0x80:
            return value, cursor
        shift += 7
    raise MachOError("invalid or unterminated export-trie ULEB128")


def _trie_exports(data, offset, size):
    if offset > len(data) or size > len(data) - offset:
        raise MachOError("export trie outside Mach-O file")
    end = offset + size
    found, visited = set(), set()

    def walk(node, prefix, depth):
        if depth > 1024 or node in visited or node >= size:
            raise MachOError("cyclic or invalid Mach-O export trie")
        visited.add(node)
        cursor = offset + node
        terminal_size, cursor = _uleb(data, cursor, end)
        terminal_end = cursor + terminal_size
        if terminal_end > end:
            raise MachOError("truncated Mach-O export trie terminal")
        if terminal_size:
            flags, terminal_cursor = _uleb(data, cursor, terminal_end)
            if flags & 0x08:
                _, terminal_cursor = _uleb(data, terminal_cursor, terminal_end)
                if terminal_cursor < terminal_end:
                    _cstring(data, terminal_cursor, terminal_end)
            else:
                _, terminal_cursor = _uleb(data, terminal_cursor, terminal_end)
                if flags & 0x10:
                    _, terminal_cursor = _uleb(data, terminal_cursor, terminal_end)
            if terminal_cursor > terminal_end:
                raise MachOError("invalid Mach-O export trie terminal")
            found.add(prefix)
        cursor = terminal_end
        if cursor >= end:
            raise MachOError("truncated Mach-O export trie child count")
        count = data[cursor]
        cursor += 1
        children = []
        for _ in range(count):
            stop = data.find(b"\0", cursor, end)
            if stop < 0:
                raise MachOError("unterminated Mach-O export trie edge")
            try:
                edge = data[cursor:stop].decode("utf-8")
            except UnicodeDecodeError as exc:
                raise MachOError("invalid UTF-8 in Mach-O export trie") from exc
            child, cursor = _uleb(data, stop + 1, end)
            children.append((child, prefix + edge))
        for child, name in children:
            walk(child, name, depth + 1)

    walk(0, "", 0)
    return found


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
    if cpu == 0x0100000c and subtype & 0x00ffffff not in (0, 1, 2):
        raise MachOError("unsupported ARM64 Mach-O CPU subtype")
    if filetype != 6:
        raise MachOError("Mach-O is not a dynamic library")
    if ncmds > 65535 or sizeofcmds > len(data) - header_size:
        raise MachOError("invalid Mach-O load command table size")
    cursor, limit = header_size, header_size + sizeofcmds
    install, deps, platform, minos, sdk = None, [], None, None, None
    symtab = None
    exports_trie = None
    platform_command_seen = False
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
            if platform_command_seen:
                raise MachOError("multiple Mach-O platform-version commands")
            platform_command_seen = True
            platform, minos, sdk = _PLATFORMS.get(plat, f"UNKNOWN_{plat}"), _version(minv), _version(sdkv)
        elif command in (0x24, 0x25, 0x2f, 0x30):
            if size < 16:
                raise MachOError("truncated legacy version command")
            version, sdkv = struct.unpack_from(endian + "II", data, cursor + 8)
            if platform_command_seen:
                raise MachOError("multiple Mach-O platform-version commands")
            platform_command_seen = True
            platform = {0x24: "MACOS", 0x25: "IOS", 0x2f: "TVOS", 0x30: "WATCHOS"}[command]
            minos, sdk = _version(version), _version(sdkv)
        elif command == 2:
            if size < 24:
                raise MachOError("truncated LC_SYMTAB")
            symtab = struct.unpack_from(endian + "IIII", data, cursor + 8)
        elif command in (0x22, 0x80000022):
            if size < 48:
                raise MachOError("truncated LC_DYLD_INFO export data")
            export_off, export_size = struct.unpack_from(endian + "II", data, cursor + 40)
            if export_size:
                if exports_trie is not None:
                    raise MachOError("multiple Mach-O export trie commands")
                exports_trie = (export_off, export_size)
        elif command == 0x80000033:
            if size < 16:
                raise MachOError("truncated LC_DYLD_EXPORTS_TRIE")
            export_off, export_size = struct.unpack_from(endian + "II", data, cursor + 8)
            if export_size:
                if exports_trie is not None:
                    raise MachOError("multiple Mach-O export trie commands")
                exports_trie = (export_off, export_size)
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
            if n_type & 1 and n_type & 0x0e != 0 and not n_type & 0x10 and not n_desc & 0x10 and strx:
                if strx >= strsize:
                    raise MachOError("symbol string index outside Mach-O string table")
                exports.append(_cstring(data, stroff + strx, stroff + strsize))
    if exports_trie:
        exports = sorted(_trie_exports(data, *exports_trie))
    return {"architecture": _CPU.get(cpu, f"cpu_{cpu}"), "platform": platform, "minimum_os": minos, "sdk_version": sdk, "install_name": install, "dependencies": sorted(set(deps)), "exports": sorted(set(exports))}


def inspect(data):
    data = bytes(data)
    if data[:4] in (b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf", b"\xbe\xba\xfe\xca", b"\xbf\xba\xfe\xca"):
        endian = ">" if data[:4] in (b"\xca\xfe\xba\xbe", b"\xca\xfe\xba\xbf") else "<"
        is64 = data[:4] in (b"\xca\xfe\xba\xbf", b"\xbf\xba\xfe\xca")
        if len(data) < 8:
            raise MachOError("truncated universal Mach-O header")
        count = struct.unpack_from(endian + "I", data, 4)[0]
        entry_size = 32 if is64 else 20
        table_end = 8 + count * entry_size
        if not count or count > 64 or table_end > len(data):
            raise MachOError("invalid universal Mach-O architecture table")
        slices, architectures, ranges = [], set(), []
        for i in range(count):
            pos = 8 + i * entry_size
            if is64:
                cpu, sub, offset, size, align, reserved = struct.unpack_from(endian + "IIQQII", data, pos)
                if reserved:
                    raise MachOError("nonzero reserved field in universal Mach-O architecture")
            else:
                cpu, sub, offset, size, align = struct.unpack_from(endian + "IIIII", data, pos)
            if not size or align > 63 or offset < table_end or offset > len(data) or size > len(data) - offset or offset % (1 << align):
                raise MachOError("universal Mach-O slice outside file")
            if any(offset < end and start < offset + size for start, end in ranges):
                raise MachOError("overlapping universal Mach-O slices")
            ranges.append((offset, offset + size))
            item = _thin(data[offset:offset + size])
            slice_cpu, slice_subtype = struct.unpack_from(("<" if data[offset:offset + 4] in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe") else ">") + "II", data, offset + 4)
            if item["architecture"] != _CPU.get(cpu) or slice_cpu != cpu or slice_subtype & 0x00ffffff != sub & 0x00ffffff:
                raise MachOError("universal Mach-O architecture table disagrees with slice")
            if item["architecture"] in architectures:
                raise MachOError("duplicate universal Mach-O architecture")
            architectures.add(item["architecture"])
            slices.append(item)
        return slices
    return [_thin(data)]
