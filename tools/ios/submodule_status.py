import re

def parse_submodule_status(lines):
    records = []
    for line in lines:
        match = re.match(r"^([ +-U])([0-9a-f]{40})\s+(.+?)(?:\s+\((.*)\))?$", line)
        if not match:
            raise ValueError(f"unrecognized submodule status: {line}")
        state, revision, path, description = match.groups()
        if state != " ":
            raise ValueError(f"submodule is not at its recorded revision: {path} ({state})")
        records.append({"path": path, "commit": revision})
    return records
