import argparse
import hashlib
import json
import os
import re
import stat
import sys
from pathlib import Path


def hash_file(path):
    result = hashlib.sha256()
    with path.open("rb") as stream:
        while True:
            chunk = stream.read(1024 * 1024)
            if not chunk:
                break
            result.update(chunk)
    return result.hexdigest()


def inventory_app(app):
    app = Path(app)
    if app.is_symlink() or not app.is_dir():
        raise ValueError("compiled RxProbe application is missing or is not a directory")
    files = {}
    directories = []
    total = 0
    for path in sorted(app.rglob("*")):
        relative = path.relative_to(app).as_posix()
        if path.is_symlink():
            raise ValueError(f"compiled app contains an unsupported symbolic link: {relative}")
        if path.is_dir():
            directories.append(relative)
            continue
        if not path.is_file():
            raise ValueError(f"compiled app contains a special file: {relative}")
        size = path.stat().st_size
        if size > 512 * 1024 * 1024 or total > 1024 * 1024 * 1024 - size or len(files) >= 65535:
            raise ValueError("compiled app exceeds the provenance inventory bounds")
        total += size
        files[relative] = {"bytes": size, "mode": stat.S_IMODE(path.stat().st_mode), "sha256": hash_file(path)}
    if not files:
        raise ValueError("compiled RxProbe application contains no files")
    return {"files": files, "directories": sorted(directories)}


def validate_toolchain(source_revision, xcode_version, xcode_build, sdk_version):
    if not all(isinstance(value, str) for value in (source_revision, xcode_version, xcode_build, sdk_version)):
        raise ValueError("source and toolchain provenance fields must be strings")
    if not re.fullmatch(r"[0-9a-f]{40}", source_revision):
        raise ValueError("source revision must be a full lowercase Git commit SHA")
    if not re.fullmatch(r"\d+(?:\.\d+){1,2}", xcode_version):
        raise ValueError("Xcode version is malformed")
    if not re.fullmatch(r"[0-9A-Za-z.-]+", xcode_build):
        raise ValueError("Xcode build identifier is malformed")
    if not re.fullmatch(r"\d+(?:\.\d+){1,2}", sdk_version):
        raise ValueError("iPhoneOS SDK version is malformed")


def record_app_provenance(app, source_revision, xcode_version, xcode_build, sdk_version, output):
    validate_toolchain(source_revision, xcode_version, xcode_build, sdk_version)
    inventory = inventory_app(app)
    metadata = {
        "schemaVersion": 1,
        "status": "compiled-app",
        "sourceRevision": source_revision,
        "toolchain": {
            "xcode": xcode_version,
            "xcodeBuild": xcode_build,
            "sdk": sdk_version,
            "targetArchitecture": "arm64",
            "deploymentTarget": "18.0",
        },
        "appFiles": inventory["files"],
        "appDirectories": inventory["directories"],
    }
    output = Path(output)
    if output.is_symlink():
        raise ValueError("compiled-app provenance output must not be a symbolic link")
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_name(output.name + ".tmp")
    try:
        temporary.write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n")
        os.replace(temporary, output)
    except OSError:
        temporary.unlink(missing_ok=True)
        raise
    return metadata


def verify_app_provenance(app, metadata_path):
    metadata_path = Path(metadata_path)
    if metadata_path.is_symlink() or not metadata_path.is_file():
        raise ValueError("compiled-app provenance metadata is missing or is not a regular file")
    if metadata_path.stat().st_size > 64 * 1024 * 1024:
        raise ValueError("compiled-app provenance metadata exceeds its size bound")
    metadata = json.loads(metadata_path.read_text())
    if (not isinstance(metadata, dict) or type(metadata.get("schemaVersion")) is not int or metadata.get("schemaVersion") != 1 or
            metadata.get("status") != "compiled-app" or not isinstance(metadata.get("toolchain"), dict) or
            not isinstance(metadata.get("appFiles"), dict) or not isinstance(metadata.get("appDirectories"), list)):
        raise ValueError("compiled-app provenance metadata has an unsupported structure")
    toolchain = metadata["toolchain"]
    validate_toolchain(metadata.get("sourceRevision", ""), toolchain.get("xcode", ""),
                       toolchain.get("xcodeBuild", ""), toolchain.get("sdk", ""))
    if toolchain.get("targetArchitecture") != "arm64" or toolchain.get("deploymentTarget") != "18.0":
        raise ValueError("compiled-app provenance has incompatible architecture or deployment target")
    actual = inventory_app(app)
    if (actual["files"] != metadata["appFiles"] or
            actual["directories"] != metadata.get("appDirectories")):
        raise ValueError("compiled app file hashes or paths differ from its recorded build provenance")
    return metadata


def main():
    parser = argparse.ArgumentParser(description="Record or verify hashes for a compiled RxProbe app")
    actions = parser.add_mutually_exclusive_group(required=True)
    actions.add_argument("--record", action="store_true")
    actions.add_argument("--verify", action="store_true")
    parser.add_argument("--app", required=True, type=Path)
    parser.add_argument("--metadata", required=True, type=Path)
    parser.add_argument("--source-revision")
    parser.add_argument("--xcode-version")
    parser.add_argument("--xcode-build")
    parser.add_argument("--sdk-version")
    parser.add_argument("--print-fields", action="store_true")
    arguments = parser.parse_args()
    try:
        if arguments.record:
            required = (arguments.source_revision, arguments.xcode_version, arguments.xcode_build, arguments.sdk_version)
            if any(value is None for value in required) or arguments.print_fields:
                raise ValueError("record mode requires source revision, Xcode version/build and SDK; it cannot print fields")
            metadata = record_app_provenance(arguments.app, *required, arguments.metadata)
        else:
            metadata = verify_app_provenance(arguments.app, arguments.metadata)
        if arguments.print_fields:
            toolchain = metadata["toolchain"]
            print("\t".join((metadata["sourceRevision"], toolchain["xcode"],
                             toolchain["xcodeBuild"], toolchain["sdk"])))
        else:
            print(f"Verified compiled-app provenance: {arguments.metadata}")
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"RxProbe app provenance failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
