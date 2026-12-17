import pathlib
import re
import subprocess


def _git(directory, *args, check=True):
    return subprocess.run(["git", "-C", str(directory), *args], check=check, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()


def _optional_gitlink(root, path, revision):
    components = pathlib.PurePosixPath(path).parts
    for count in range(len(components) - 1, -1, -1):
        parent = root.joinpath(*components[:count])
        config = parent / ".gitmodules"
        if not config.is_file():
            continue
        relative = pathlib.PurePosixPath(*components[count:]).as_posix()
        try:
            pairs = _git(parent, "config", "--file", str(config), "--get-regexp", r"^submodule\..*\.path$").splitlines()
        except subprocess.CalledProcessError:
            continue
        for pair in pairs:
            key, configured_path = pair.split(None, 1)
            if configured_path != relative:
                continue
            section = key[len("submodule."):-len(".path")]
            update = _git(parent, "config", "--file", str(config), "--get", f"submodule.{section}.update", check=False)
            if update != "none":
                return False
            tree = _git(parent, "ls-tree", "HEAD", "--", relative)
            match = re.fullmatch(r"160000 commit ([0-9a-f]{40})\t(.+)", tree)
            return bool(match and match.group(1) == revision and match.group(2) == relative)
    return False


def parse_submodule_status(lines, root=None):
    root = pathlib.Path(root).resolve() if root is not None else None
    records = []
    for line in lines:
        match = re.match(r"^([ +-U])([0-9a-f]{40})\s+(.+?)(?:\s+\((.*)\))?$", line)
        if not match:
            raise ValueError(f"unrecognized submodule status: {line}")
        state, revision, path, description = match.groups()
        if state == "-" and root is not None and _optional_gitlink(root, path, revision):
            records.append({"path": path, "commit": revision})
            continue
        if state != " ":
            raise ValueError(f"submodule is not at its recorded revision: {path} ({state})")
        records.append({"path": path, "commit": revision})
    return records


def validate_checkout(root):
    root = pathlib.Path(root).resolve()
    commit = _git(root, "rev-parse", "HEAD")
    if subprocess.run(["git", "-C", str(root), "diff-index", "--quiet", "--ignore-submodules=all", "HEAD", "--"]).returncode:
        raise ValueError("tracked source changes are present; refusing to attest a non-committed build")
    if _git(root, "status", "--porcelain", "--untracked-files=all", "--ignore-submodules=all"):
        raise ValueError("untracked source files are present; refusing to attest a non-clean build")
    lines = subprocess.run(["git", "-C", str(root), "submodule", "status", "--recursive"], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.splitlines()
    records = parse_submodule_status(lines, root)
    for line in lines:
        match = re.match(r"^([ +-U])([0-9a-f]{40})\s+(.+?)(?:\s+\((.*)\))?$", line)
        if match and match.group(1) == " ":
            path = root.joinpath(*pathlib.PurePosixPath(match.group(3)).parts)
            if subprocess.run(["git", "-C", str(path), "diff-index", "--quiet", "--ignore-submodules=all", "HEAD", "--"]).returncode:
                raise ValueError(f"tracked submodule source changes are present: {match.group(3)}")
            if _git(path, "status", "--porcelain", "--untracked-files=all", "--ignore-submodules=all"):
                raise ValueError(f"untracked submodule source files are present: {match.group(3)}")
    return commit, records
