import pathlib
import plistlib
import struct

REPOSITORY_ROOT = pathlib.Path(__file__).resolve().parents[2]
ICON_DIRECTORY = REPOSITORY_ROOT / "core/recompiler/player/AppIcons"
ICON_DIMENSIONS = {
    "RecompileXIcon-60@2x.png": 120,
    "RecompileXIcon-76@2x.png": 152,
    "RecompileXIcon-20.png": 20,
    "RecompileXIcon-20@2x.png": 40,
    "RecompileXIcon-20@3x.png": 60,
    "RecompileXIcon-29.png": 29,
    "RecompileXIcon-29@2x.png": 58,
    "RecompileXIcon-29@3x.png": 87,
    "RecompileXIcon-40.png": 40,
    "RecompileXIcon-40@2x.png": 80,
    "RecompileXIcon-40@3x.png": 120,
    "RecompileXIcon-60@3x.png": 180,
    "RecompileXIcon-76.png": 76,
    "RecompileXIcon-83.5@2x.png": 167,
    "RecompileXIcon-1024.png": 1024,
}
ICON_FILES = tuple(ICON_DIMENSIONS)
ICON_BUNDLE_NAMES = tuple(pathlib.Path(name).stem for name in ICON_FILES)


def read_icon_files():
    result = {}
    for name, dimension in ICON_DIMENSIONS.items():
        path = ICON_DIRECTORY / name
        data = path.read_bytes()
        if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
            raise ValueError(f"invalid RecompileX icon PNG: {path}")
        width, height = struct.unpack_from(">II", data, 16)
        if width != dimension or height != dimension:
            raise ValueError(f"incorrect RecompileX icon dimensions: {path}")
        result[name] = data
    return result


def _set_primary_icon(icons):
    if not isinstance(icons, dict):
        raise ValueError("application icon metadata must be a dictionary")
    result = dict(icons)
    primary = result.get("CFBundlePrimaryIcon", {})
    if not isinstance(primary, dict):
        raise ValueError("primary application icon metadata must be a dictionary")
    primary = dict(primary)
    primary.pop("CFBundleIconName", None)
    primary["CFBundleIconFiles"] = list(ICON_BUNDLE_NAMES)
    primary["UIPrerenderedIcon"] = False
    result["CFBundlePrimaryIcon"] = primary
    return result


def brand_info_plist(data):
    try:
        info = plistlib.loads(data)
    except (plistlib.InvalidFileException, ValueError) as error:
        raise ValueError(f"application Info.plist is invalid: {error}") from error
    if not isinstance(info, dict):
        raise ValueError("application Info.plist root must be a dictionary")
    executable = info.get("CFBundleExecutable")
    bundle_identifier = info.get("CFBundleIdentifier")
    if not isinstance(executable, str) or not executable:
        raise ValueError("application Info.plist has no executable name")
    if not isinstance(bundle_identifier, str) or not bundle_identifier:
        raise ValueError("application Info.plist has no bundle identifier")
    info["CFBundleDisplayName"] = "RecompileX"
    info["CFBundleName"] = "RecompileX"
    info["CFBundleIcons"] = _set_primary_icon(info.get("CFBundleIcons", {}))
    info["CFBundleIcons~ipad"] = _set_primary_icon(info.get("CFBundleIcons~ipad", {}))
    if info.get("CFBundleExecutable") != executable or info.get("CFBundleIdentifier") != bundle_identifier:
        raise ValueError("branding changed the application executable or bundle identifier")
    file_format = plistlib.FMT_BINARY if data.startswith(b"bplist00") else plistlib.FMT_XML
    return plistlib.dumps(info, fmt=file_format, sort_keys=False)
