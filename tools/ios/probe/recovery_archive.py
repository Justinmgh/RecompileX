import argparse
import os
import shutil
import stat
import sys
import tarfile
import tempfile
from pathlib import Path, PurePosixPath

from app_provenance import verify_app_provenance


APP_NAME = "RxProbe.app"
METADATA_NAME = "rxprobe-app-provenance.json"
MAX_MEMBERS = 131073
MAX_FILE_SIZE = 512 * 1024 * 1024
MAX_TOTAL_SIZE = 1024 * 1024 * 1024
MAX_METADATA_SIZE = 64 * 1024 * 1024
MAX_ARCHIVE_SIZE = MAX_TOTAL_SIZE + 128 * 1024 * 1024


def checked_members(archive):
    members = []
    seen = set()
    total = 0
    roots = set()
    for member in archive:
        if len(members) >= MAX_MEMBERS:
            raise ValueError("recovery archive member count is outside the supported bounds")
        name = member.name.rstrip("/")
        path = PurePosixPath(name)
        if (not name or path.is_absolute() or path.as_posix() != name or
                any(part in ("", ".", "..") for part in path.parts) or
                "\\" in name or name in seen):
            raise ValueError(f"recovery archive contains an unsafe or duplicate path: {member.name}")
        seen.add(name)
        roots.add(path.parts[0])
        if member.mode & 0o7000:
            raise ValueError(f"recovery archive contains privileged permission bits: {name}")
        if member.isdir():
            if not name.startswith(APP_NAME + "/") and name != APP_NAME:
                raise ValueError(f"recovery archive contains an unexpected directory: {name}")
        elif member.isfile():
            if name == METADATA_NAME:
                if member.size > MAX_METADATA_SIZE:
                    raise ValueError("recovery provenance metadata exceeds its size bound")
            elif not name.startswith(APP_NAME + "/"):
                raise ValueError(f"recovery archive contains an unexpected file: {name}")
            if member.size > MAX_FILE_SIZE or total > MAX_TOTAL_SIZE - member.size:
                raise ValueError("recovery archive contents exceed the supported size bounds")
            total += member.size
        else:
            raise ValueError(f"recovery archive contains a link or special file: {name}")
        members.append(member)
    if not members:
        raise ValueError("recovery archive member count is outside the supported bounds")
    if roots != {APP_NAME, METADATA_NAME}:
        raise ValueError("recovery archive must contain only the compiled app and provenance metadata")
    if APP_NAME not in seen or METADATA_NAME not in seen:
        raise ValueError("recovery archive is missing the compiled app root or provenance metadata")
    return members


def create_recovery_archive(app, metadata_path, output):
    app = Path(app)
    metadata_path = Path(metadata_path)
    output = Path(output)
    if app.name != APP_NAME:
        raise ValueError(f"compiled app must be named {APP_NAME}")
    verify_app_provenance(app, metadata_path)
    output.parent.mkdir(parents=True, exist_ok=True)
    if output.exists() or output.is_symlink():
        raise ValueError(f"refusing to replace an existing recovery archive: {output}")
    descriptor, temporary_name = tempfile.mkstemp(prefix=output.name + ".", suffix=".tmp", dir=output.parent)
    os.close(descriptor)
    temporary = Path(temporary_name)
    try:
        with tarfile.open(temporary, mode="w:gz", format=tarfile.PAX_FORMAT) as archive:
            archive.add(app, arcname=APP_NAME, recursive=False)
            for path in sorted(app.rglob("*")):
                archive.add(path, arcname=(Path(APP_NAME) / path.relative_to(app)).as_posix(), recursive=False)
            archive.add(metadata_path, arcname=METADATA_NAME, recursive=False)
        with tarfile.open(temporary, mode="r:gz") as archive:
            checked_members(archive)
        verify_recovery_archive(temporary)
        os.link(temporary, output)
        try:
            temporary.unlink()
        except OSError:
            output.unlink(missing_ok=True)
            raise
    except (OSError, tarfile.TarError, ValueError):
        temporary.unlink(missing_ok=True)
        raise
    return output


def extract_recovery_archive(archive_path, destination):
    archive_path = Path(archive_path)
    destination = Path(destination)
    if archive_path.is_symlink() or not archive_path.is_file():
        raise ValueError("recovery archive is missing or is not a regular file")
    if archive_path.stat().st_size > MAX_ARCHIVE_SIZE:
        raise ValueError("recovery archive exceeds its compressed size bound")
    if destination.exists() or destination.is_symlink():
        raise ValueError(f"recovery destination already exists: {destination}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = Path(tempfile.mkdtemp(prefix=destination.name + ".", dir=destination.parent))
    try:
        directory_modes = []
        with tarfile.open(archive_path, mode="r|gz") as archive:
            members = checked_members(archive)
        with tarfile.open(archive_path, mode="r:gz") as archive:
            members = checked_members(archive)
            for member in members:
                relative = PurePosixPath(member.name.rstrip("/"))
                target = temporary.joinpath(*relative.parts)
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                    directory_modes.append((target, stat.S_IMODE(member.mode)))
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                source = archive.extractfile(member)
                if source is None:
                    raise ValueError(f"cannot read recovery archive member: {member.name}")
                with source, target.open("xb") as output:
                    shutil.copyfileobj(source, output, length=1024 * 1024)
                target.chmod(stat.S_IMODE(member.mode))
        verify_app_provenance(temporary / APP_NAME, temporary / METADATA_NAME)
        for path, mode in reversed(directory_modes):
            path.chmod(mode)
        os.replace(temporary, destination)
    except (OSError, tarfile.TarError, ValueError):
        shutil.rmtree(temporary, ignore_errors=True)
        raise
    return destination


def verify_recovery_archive(archive_path):
    with tempfile.TemporaryDirectory(prefix="rxprobe-recovery-verify-") as directory:
        destination = Path(directory) / "recovered"
        extract_recovery_archive(archive_path, destination)
        return verify_app_provenance(destination / APP_NAME, destination / METADATA_NAME)


def main():
    parser = argparse.ArgumentParser(description="Create or recover a non-installable RxProbe compiled-app archive")
    actions = parser.add_mutually_exclusive_group(required=True)
    actions.add_argument("--create", action="store_true")
    actions.add_argument("--extract", action="store_true")
    actions.add_argument("--verify", action="store_true")
    parser.add_argument("--app", type=Path)
    parser.add_argument("--metadata", type=Path)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--destination", type=Path)
    arguments = parser.parse_args()
    try:
        if arguments.create:
            if arguments.app is None or arguments.metadata is None or arguments.destination is not None:
                raise ValueError("create mode requires --app and --metadata and does not accept --destination")
            create_recovery_archive(arguments.app, arguments.metadata, arguments.archive)
            verify_recovery_archive(arguments.archive)
            print(f"Verified non-installable compiled-app recovery archive: {arguments.archive}")
        elif arguments.extract:
            if arguments.destination is None or arguments.app is not None or arguments.metadata is not None:
                raise ValueError("extract mode requires --destination and does not accept --app or --metadata")
            extract_recovery_archive(arguments.archive, arguments.destination)
            print(f"Verified recovered app and provenance at: {arguments.destination}")
        else:
            if arguments.app is not None or arguments.metadata is not None or arguments.destination is not None:
                raise ValueError("verify mode accepts only --archive")
            metadata = verify_recovery_archive(arguments.archive)
            print(f"Verified non-installable recovery archive for source {metadata['sourceRevision']}")
    except (OSError, ValueError, tarfile.TarError) as error:
        print(f"RxProbe recovery archive failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
