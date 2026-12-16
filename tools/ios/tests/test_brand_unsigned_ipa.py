#!/usr/bin/env python3
import hashlib
import importlib.util
import json
import pathlib
import plistlib
import stat
import struct
import subprocess
import sys
import tempfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[3]
script = root / "tools/ios/brand-unsigned-ipa.py"
convert_source = root / "tools/ios/convert_game.py"
convert_spec = importlib.util.spec_from_file_location("recompilex_convert_game", convert_source)
convert_game = importlib.util.module_from_spec(convert_spec)
convert_spec.loader.exec_module(convert_game)
sys.path.insert(0, str(root / "tools/ios"))
from recompilex_branding import ICON_BUNDLE_NAMES, ICON_FILES, ICON_DIMENSIONS, read_icon_files

native_info = plistlib.loads((root / "core/recompiler/player/Info.plist").read_bytes())
if native_info.get("CFBundleDisplayName") != "RecompileX" or native_info.get("CFBundleExecutable") != "RxPlayer":
    sys.exit("native player Info.plist does not preserve the RecompileX name and RxPlayer executable")
for key in ("CFBundleIcons", "CFBundleIcons~ipad"):
    names = native_info[key]["CFBundlePrimaryIcon"]["CFBundleIconFiles"]
    if names != list(ICON_BUNDLE_NAMES):
        sys.exit(f"native player Info.plist has incompatible {key} metadata")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def make_unsigned_ipa(path, signed_marker=False, signed_macho=False, signed_profile=False):
    app = "Payload/RxPlayer.app"
    info = {
        "CFBundleExecutable": "RxPlayer",
        "CFBundleIdentifier": "com.recompilex.player",
        "CFBundleName": "RxPlayer",
        "CFBundleDisplayName": "RxPlayer",
        "CFBundleVersion": "17",
        "UIApplicationSceneManifest": {"UIApplicationSupportsMultipleScenes": False},
    }
    members = {
        f"{app}/Info.plist": plistlib.dumps(info),
        f"{app}/RxPlayer": b"native player executable fixture",
        f"{app}/Frameworks/Game.dylib": b"game library bytes",
        f"{app}/Frameworks/librx_runtime.dylib": b"runtime library bytes",
        f"{app}/Frameworks/libMoltenVK.dylib": b"MoltenVK bytes",
        f"{app}/RecompileXBuildManifest.json": json.dumps({"libraries": []}).encode(),
        f"{app}/Documents/game-resource.dat": b"resource bytes",
        f"{app}/RxPlayer.entitlements": b"entitlement fixture",
    }
    for index in range(414):
        members[f"{app}/Frameworks/library-{index:03}.prx"] = f"PRX fixture {index}".encode()
    if signed_marker:
        members[f"{app}/_CodeSignature/CodeResources"] = b"signed bundle resource seal"
    if signed_profile:
        members[f"{app}/embedded/adhoc.mobileprovision"] = b"provisioning profile"
    if signed_macho:
        header = struct.pack("<IiiIIIII", 0xFEEDFACF, 0x0100000C, 0, 2, 1, 16, 0, 0)
        signature_command = struct.pack("<IIII", 0x1D, 16, len(header) + 16, 1)
        members[f"{app}/RxPlayer"] = header + signature_command + b"\x00"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in members.items():
            archive.writestr(name, content)
    return members


with tempfile.TemporaryDirectory(prefix="recompilex-brand-ipa-") as temporary:
    work = pathlib.Path(temporary)
    input_ipa = work / "DreamingSarah-original.ipa"
    output_ipa = work / "DreamingSarah-RecompileX.ipa"
    output_zip = work / "DreamingSarah-RecompileX.zip"
    original_members = make_unsigned_ipa(input_ipa)
    input_hash = digest(input_ipa.read_bytes())
    result = subprocess.run(
        [sys.executable, str(script), "--ipa", str(input_ipa), "--output", str(output_ipa), "--zip-output", str(output_zip)],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if result.returncode != 0:
        sys.exit(f"unsigned IPA branding failed: {result.stdout}\n{result.stderr}")
    if digest(input_ipa.read_bytes()) != input_hash:
        sys.exit("branding modified the original unsigned IPA")
    icon_data = read_icon_files()
    if ICON_BUNDLE_NAMES[:2] != ("RecompileXIcon-60@2x", "RecompileXIcon-76@2x"):
        sys.exit("icon metadata order is incompatible with LiveContainer's 60x60 and 76x76 icon handling")
    with zipfile.ZipFile(output_ipa) as archive:
        if archive.testzip() is not None:
            sys.exit("branded IPA failed ZIP integrity")
        app = "Payload/RxPlayer.app"
        output_names = set(archive.namelist())
        expected_icon_paths = {f"{app}/{name}" for name in ICON_FILES}
        if not expected_icon_paths.issubset(output_names):
            sys.exit("branded IPA is missing generated icon derivatives")
        info = plistlib.loads(archive.read(f"{app}/Info.plist"))
        if info.get("CFBundleDisplayName") != "RecompileX" or info.get("CFBundleName") != "RecompileX":
            sys.exit("branded IPA does not use the RecompileX display name")
        if info.get("CFBundleExecutable") != "RxPlayer" or info.get("CFBundleIdentifier") != "com.recompilex.player":
            sys.exit("branding changed the RxPlayer executable or bundle identifier")
        if info.get("UIApplicationSceneManifest") != {"UIApplicationSupportsMultipleScenes": False}:
            sys.exit("branding changed unrelated Info.plist metadata")
        for key in ("CFBundleIcons", "CFBundleIcons~ipad"):
            icon_files = info[key]["CFBundlePrimaryIcon"]["CFBundleIconFiles"]
            if icon_files != list(ICON_BUNDLE_NAMES):
                sys.exit(f"incorrect {key} icon metadata")
        for name in ICON_FILES:
            if archive.read(f"{app}/{name}") != icon_data[name]:
                sys.exit(f"incorrect icon bytes for {name}")
            permissions = stat.S_IMODE(archive.getinfo(f"{app}/{name}").external_attr >> 16)
            if permissions != 0o644:
                sys.exit(f"incorrect application icon permissions for {name}: {permissions:o}")
        for name, content in original_members.items():
            if name == f"{app}/Info.plist":
                continue
            if archive.read(name) != content:
                sys.exit(f"branding changed an existing IPA member: {name}")
        prx_members = [name for name in archive.namelist() if name.endswith(".prx")]
        if len(prx_members) != 414 or any(digest(archive.read(name)) != digest(original_members[name]) for name in prx_members):
            sys.exit("branding changed the PRX count or a PRX binary hash")
    with zipfile.ZipFile(output_zip) as archive:
        if archive.testzip() is not None or archive.namelist() != [output_ipa.name]:
            sys.exit("LiveContainer ZIP did not pass integrity or contain the branded IPA")
        if archive.read(output_ipa.name) != output_ipa.read_bytes():
            sys.exit("LiveContainer ZIP does not contain the exact branded IPA")
    if not output_ipa.exists() or not output_zip.exists():
        sys.exit("branding did not produce both the IPA and LiveContainer ZIP")

    conversion_output = work / "converted"
    conversion_output.mkdir()
    game_library = work / "Game.dylib"
    game_library.write_bytes(b"converted Game.dylib fixture")
    converted_ipa = convert_game.package(output_ipa, game_library, conversion_output, "DreamingSarah")
    with zipfile.ZipFile(converted_ipa) as archive:
        if archive.read(f"{app}/Frameworks/Game.dylib") != game_library.read_bytes():
            sys.exit("game conversion did not add its generated Game.dylib")
        if any(archive.read(f"{app}/{name}") != icon_data[name] for name in ICON_FILES):
            sys.exit("game conversion did not preserve RecompileX branding")

    existing_output = subprocess.run(
        [sys.executable, str(script), "--ipa", str(input_ipa), "--output", str(output_ipa), "--zip-output", str(work / "second.zip")],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if existing_output.returncode == 0 or "already exists" not in existing_output.stderr:
        sys.exit("branding overwrote an existing IPA output")

    for label, signed_marker, signed_macho, signed_profile in (
        ("CodeResources", True, False, False),
        ("Mach-O signature", False, True, False),
        ("provisioning profile", False, False, True),
    ):
        signed_ipa = work / f"signed-{label.replace(' ', '-')}.ipa"
        make_unsigned_ipa(signed_ipa, signed_marker=signed_marker, signed_macho=signed_macho, signed_profile=signed_profile)
        rejected = subprocess.run(
            [sys.executable, str(script), "--ipa", str(signed_ipa), "--output", str(work / f"{label}.ipa")],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        if rejected.returncode == 0 or "signed" not in rejected.stderr:
            sys.exit(f"branding accepted a signed IPA ({label})")

    invalid_extension = subprocess.run(
        [sys.executable, str(script), "--ipa", str(input_ipa), "--output", str(work / "invalid-output.tar")],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if invalid_extension.returncode == 0 or "must use the .ipa extension" not in invalid_extension.stderr:
        sys.exit("branding accepted an output path outside the IPA packaging workflow")

print(f"unsigned IPA branding fixtures passed: {len(ICON_FILES)} icon sizes, {len(ICON_DIMENSIONS)} metadata sizes, 414 PRX hashes, input preservation, Info.plist compatibility, LiveContainer ZIP, conversion retention, and signed-input rejection")
