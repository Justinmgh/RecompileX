#!/usr/bin/env python3
import argparse
import hashlib
import os
import pathlib
import plistlib
import re
import stat
import struct
import subprocess
import sys
import tempfile
import zipfile

from recompilex_branding import ICON_FILES, brand_info_plist, read_icon_files

SIGNED_MARKERS = ("CodeResources", "embedded.mobileprovision", ".provisionprofile")
MACHO_MAGICS = {
    b"\xfe\xed\xfa\xce": (">", 28),
    b"\xce\xfa\xed\xfe": ("<", 28),
    b"\xfe\xed\xfa\xcf": (">", 32),
    b"\xcf\xfa\xed\xfe": ("<", 32),
}
FAT_MAGICS = {
    b"\xca\xfe\xba\xbe": (">", False),
    b"\xbe\xba\xfe\xca": ("<", False),
    b"\xca\xfe\xba\xbf": (">", True),
    b"\xbf\xba\xfe\xca": ("<", True),
}


def read_at(stream, offset, size):
    stream.seek(offset)
    data = stream.read(size)
    if len(data) != size:
        raise ValueError("truncated Mach-O data")
    return data


def has_signature_in_slice(stream, offset, size):
    magic = read_at(stream, offset, 4)
    if magic not in MACHO_MAGICS:
        return None
    endian, header_size = MACHO_MAGICS[magic]
    if size < header_size:
        raise ValueError("truncated Mach-O header")
    header = read_at(stream, offset, header_size)
    command_count, command_bytes = struct.unpack_from(endian + "II", header, 16)
    command_start = offset + header_size
    command_end = command_start + command_bytes
    if command_end > offset + size or command_count > command_bytes // 8:
        raise ValueError("invalid Mach-O load command bounds")
    cursor = command_start
    for _ in range(command_count):
        command, command_size = struct.unpack(endian + "II", read_at(stream, cursor, 8))
        if command_size < 8 or cursor + command_size > command_end:
            raise ValueError("invalid Mach-O load command size")
        if command == 0x1D:
            return True
        cursor += command_size
    if cursor != command_end:
        raise ValueError("Mach-O load command size does not match its header")
    return False


def has_code_signature(stream, size):
    magic = read_at(stream, 0, min(size, 4))
    if magic in MACHO_MAGICS:
        return has_signature_in_slice(stream, 0, size)
    if magic not in FAT_MAGICS:
        return False
    endian, fat64 = FAT_MAGICS[magic]
    if size < 8:
        raise ValueError("truncated universal Mach-O header")
    architecture_count = struct.unpack(endian + "I", read_at(stream, 4, 4))[0]
    record_size = 32 if fat64 else 20
    record_end = 8 + architecture_count * record_size
    if architecture_count == 0 or record_end > size:
        raise ValueError("invalid universal Mach-O architecture table")
    for index in range(architecture_count):
        record = read_at(stream, 8 + index * record_size, record_size)
        if fat64:
            slice_offset, slice_size = struct.unpack_from(endian + "QQ", record, 8)
        else:
            slice_offset, slice_size = struct.unpack_from(endian + "II", record, 8)
        if slice_offset < record_end or slice_size == 0 or slice_offset + slice_size > size:
            raise ValueError("universal Mach-O slice is out of bounds")
        if has_signature_in_slice(stream, slice_offset, slice_size):
            return True
    return False


def reject_signed_archive(archive, infos):
    for info in infos:
        path = pathlib.PurePosixPath(info.filename)
        if "_CodeSignature" in path.parts or path.name in SIGNED_MARKERS or path.name.endswith((".provisionprofile", ".mobileprovision")):
            raise ValueError(f"signed or provisioned IPA is unsupported: {info.filename}")
        with archive.open(info) as stream:
            magic = stream.read(4)
            if magic not in MACHO_MAGICS and magic not in FAT_MAGICS:
                continue
            try:
                signed = has_code_signature(stream, info.file_size)
            except ValueError as error:
                raise ValueError(f"cannot verify Mach-O signature state for {info.filename}: {error}") from error
            if signed:
                raise ValueError(f"signed Mach-O is unsupported: {info.filename}")


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def app_info_member(infos):
    matches = [info for info in infos if re.fullmatch(r"Payload/[^/]+\.app/Info\.plist", info.filename)]
    if len(matches) != 1:
        raise ValueError("IPA must contain exactly one application Info.plist")
    return matches[0]


def write_branded_ipa(input_path, output_path, zip_output_path):
    if input_path.suffix != ".ipa" or output_path.suffix != ".ipa":
        raise ValueError("input and output application archives must use the .ipa extension")
    if zip_output_path.suffix != ".zip":
        raise ValueError("LiveContainer package output must use the .zip extension")
    if input_path == output_path or input_path == zip_output_path:
        raise ValueError("input IPA, output IPA and LiveContainer ZIP must be separate files")
    if output_path == zip_output_path:
        raise ValueError("output IPA and LiveContainer ZIP must be separate files")
    if output_path.exists():
        raise ValueError(f"output IPA already exists: {output_path}")
    if zip_output_path.exists():
        raise ValueError(f"output ZIP already exists: {zip_output_path}")
    if not input_path.is_file():
        raise ValueError(f"input IPA does not exist: {input_path}")
    icons = read_icon_files()
    output_path.parent.mkdir(parents=True, exist_ok=True)
    zip_output_path.parent.mkdir(parents=True, exist_ok=True)
    temporary_path = None
    try:
        with zipfile.ZipFile(input_path, "r") as source:
            infos = source.infolist()
            if len({info.filename for info in infos}) != len(infos):
                raise ValueError("IPA contains duplicate ZIP member names")
            damaged = source.testzip()
            if damaged is not None:
                raise ValueError(f"IPA ZIP integrity check failed at {damaged}")
            reject_signed_archive(source, infos)
            info_member = app_info_member(infos)
            app_root = str(pathlib.PurePosixPath(info_member.filename).parent)
            icon_members = {name: f"{app_root}/{name}" for name in ICON_FILES}
            app_executable = source.read(info_member)
            branded_info = brand_info_plist(app_executable)
            info_data = plistlib.loads(branded_info)
            executable_member = f"{app_root}/{info_data['CFBundleExecutable']}"
            if executable_member not in {info.filename for info in infos}:
                raise ValueError("application executable named in Info.plist is missing")
            original_info = plistlib.loads(app_executable)
            if info_data["CFBundleExecutable"] != original_info["CFBundleExecutable"] or info_data["CFBundleIdentifier"] != original_info["CFBundleIdentifier"]:
                raise ValueError("branding changed the application executable or bundle identifier")
            member_hashes = {}
            output_path.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(prefix=f".{output_path.name}.", suffix=".tmp", dir=output_path.parent, delete=False) as temporary:
                temporary_path = pathlib.Path(temporary.name)
            with zipfile.ZipFile(temporary_path, "w", allowZip64=True) as target:
                target.comment = source.comment
                replaced = set()
                for info in infos:
                    if info.filename == info_member.filename:
                        content = branded_info
                    elif info.filename in icon_members.values():
                        icon_name = pathlib.PurePosixPath(info.filename).name
                        content = icons[icon_name]
                    else:
                        content = source.read(info)
                    member_hashes[info.filename] = sha256(content)
                    target.writestr(info, content)
                    if info.filename == info_member.filename:
                        replaced.add(info.filename)
                    if info.filename in icon_members.values():
                        replaced.add(info.filename)
                for icon_name, member_name in icon_members.items():
                    if member_name not in replaced:
                        icon_info = zipfile.ZipInfo(f"{app_root}/{icon_name}")
                        icon_info.compress_type = zipfile.ZIP_DEFLATED
                        icon_info.external_attr = (stat.S_IFREG | 0o644) << 16
                        target.writestr(icon_info, icons[icon_name])
        with zipfile.ZipFile(temporary_path, "r") as verified:
            if verified.testzip() is not None:
                raise ValueError("branded IPA failed ZIP integrity verification")
            verified_names = {info.filename for info in verified.infolist()}
            if not set(icon_members.values()).issubset(verified_names):
                raise ValueError("branded IPA is missing RecompileX icon files")
            for name, digest in member_hashes.items():
                if name == info_member.filename or name in icon_members.values():
                    continue
                if sha256(verified.read(name)) != digest:
                    raise ValueError(f"branding changed an unrelated IPA member: {name}")
            for icon_name, member_name in icon_members.items():
                if verified.read(member_name) != icons[icon_name]:
                    raise ValueError(f"branded IPA has incorrect icon contents: {icon_name}")
            result_info = plistlib.loads(verified.read(info_member.filename))
            if result_info.get("CFBundleDisplayName") != "RecompileX" or result_info.get("CFBundleName") != "RecompileX":
                raise ValueError("branded IPA has incorrect application display metadata")
            if result_info.get("CFBundleExecutable") != original_info["CFBundleExecutable"] or result_info.get("CFBundleIdentifier") != original_info["CFBundleIdentifier"]:
                raise ValueError("branded IPA changed the executable or bundle identifier")
        os.replace(temporary_path, output_path)
        temporary_path = None
        package_script = pathlib.Path(__file__).with_name("package-unsigned-ipa.sh")
        subprocess.run(["bash", str(package_script), str(output_path), str(zip_output_path)], check=True)
    finally:
        if temporary_path is not None:
            temporary_path.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description="Apply RecompileX icons to an unsigned iOS IPA without rebuilding game binaries.")
    parser.add_argument("--ipa", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--zip-output", type=pathlib.Path)
    args = parser.parse_args()
    input_path = args.ipa.expanduser().resolve()
    output_path = args.output.expanduser().resolve()
    zip_output_path = (args.zip_output or output_path.with_suffix(".zip")).expanduser().resolve()
    try:
        write_branded_ipa(input_path, output_path, zip_output_path)
    except (OSError, ValueError, RuntimeError, NotImplementedError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        sys.exit(f"branding failed: {error}")
    print(f"branded unsigned IPA: {output_path}")
    print(f"LiveContainer ZIP: {zip_output_path}")


if __name__ == "__main__":
    main()
