#!/usr/bin/env python3
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import zipfile
from macho_inspect import MachOError, inspect
from ipa_compatibility import verify_agc_export_recovery

parser = argparse.ArgumentParser()
parser.add_argument("--ipa", type=pathlib.Path, required=True)
parser.add_argument("--source-commit", required=True)
parser.add_argument("--target-manifest", type=pathlib.Path, required=True)
parser.add_argument("--library", choices=("libSceAgcDriver", "libc"), default="libSceAgcDriver")
parser.add_argument("--output", type=pathlib.Path, required=True)
parser.add_argument("--repository", type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[2])
args = parser.parse_args()
if not re.fullmatch(r"[0-9a-f]{40}", args.source_commit):
    sys.exit("--source-commit must be the full commit SHA recorded for the Codemagic build that produced the base IPA")
ipa_path = args.ipa.resolve()
target = json.loads(args.target_manifest.read_text(encoding="utf-8"))
if target.get("schema") != 1 or target.get("build_mode") != args.library:
    sys.exit(f"--target-manifest must come from the targeted {args.library} build")
repository = args.repository.resolve()
subprocess.run(["git", "-C", str(repository), "cat-file", "-e", f"{args.source_commit}^{{commit}}"], check=True)
if not zipfile.is_zipfile(ipa_path):
    sys.exit("base IPA is not a valid ZIP archive")
with zipfile.ZipFile(ipa_path) as archive:
    infos = archive.infolist()
    names = [item.filename for item in infos]
    if len(set(names)) != len(names):
        sys.exit("base IPA has duplicate ZIP paths")
    if any(item.flag_bits & 1 for item in infos):
        sys.exit("encrypted ZIP members are not supported")
    corrupt_member = archive.testzip()
    if corrupt_member is not None:
        sys.exit(f"base IPA fails ZIP integrity validation at {corrupt_member}")
    manifest_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RecompileXBuildManifest\.json", item.filename)]
    if len(manifest_members) > 1:
        sys.exit("base IPA contains multiple embedded RecompileX build manifests")
    embedded_manifest = json.loads(archive.read(manifest_members[0])) if manifest_members else None
    library_path = re.compile(rf"Payload/[^/]+\.app/Frameworks/{re.escape(args.library)}\.prx")
    prx = [item for item in infos if library_path.fullmatch(item.filename)]
    game = [item for item in infos if item.filename.endswith("/Frameworks/Game.dylib")]
    player = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RxPlayer", item.filename)]
    runtime = [item for item in infos if item.filename.endswith("/Frameworks/librx_runtime.dylib")]
    moltenvk = [item for item in infos if item.filename.endswith("/Frameworks/libMoltenVK.dylib")]
    if len(prx) != 1 or len(game) > 1 or len(player) != 1 or len(runtime) != 1 or len(moltenvk) != 1:
        sys.exit(f"base IPA must contain one player, runtime, MoltenVK and {args.library} PRX, and at most one Game.dylib")
    binaries = [(item.filename, archive.read(item)) for item in infos if item.filename.endswith(".prx")]

entries = []
for name, binary in binaries:
    try:
        slices = inspect(binary)
    except MachOError as exc:
        sys.exit(f"base IPA library is not a valid Mach-O binary ({name}): {exc}")
    if len(slices) != 1 or slices[0]["architecture"] != "arm64":
        sys.exit(f"base IPA library is not a single-architecture arm64 binary: {name}")
    info = slices[0]
    if info["platform"] != "IOS" or not info["minimum_os"] or not info["sdk_version"]:
        sys.exit(f"base IPA library is not a verifiable arm64 iPhoneOS binary: {name}")
    if not info["install_name"]:
        sys.exit(f"base IPA library has no Mach-O install name: {name}")
    if name.endswith(f"{args.library}.prx") and info["sdk_version"] != target["target"]["sdk_version"]:
        sys.exit(f"base {args.library} PRX SDK {info['sdk_version']} differs from targeted build SDK {target['target']['sdk_version']}")
    info["architecture"] = [info["architecture"]]
    entry = {"name": pathlib.PurePosixPath(name).name, "sha256": hashlib.sha256(binary).hexdigest(), "size": len(binary), **info}
    entries.append(entry)
target_entries = [entry for entry in entries if entry["name"] == f"{args.library}.prx"]
if len(target_entries) != 1 or target_entries[0]["minimum_os"] != target["target"]["deployment_target"] or target_entries[0]["sdk_version"] != target["target"]["sdk_version"]:
    sys.exit(f"base {args.library} PRX deployment target or SDK differs from the targeted build")
if not re.fullmatch(r"[0-9a-f]{40}", str(target.get("source_commit", ""))):
    sys.exit("target manifest must contain a full source revision")
effective_commit = args.source_commit
replacement_history = []
agc_recovery = None
if embedded_manifest:
    if embedded_manifest.get("schema") != 1 or embedded_manifest.get("build_mode") not in ("all", "repacked"):
        sys.exit("embedded IPA manifest must be schema 1 from a full or repacked iOS library build")
    if embedded_manifest.get("source_commit") != args.source_commit:
        sys.exit("--source-commit differs from the embedded original full-library source revision")
    for field in ("architecture", "triple", "platform", "deployment_target", "sdk_version"):
        if embedded_manifest.get("target", {}).get(field) != target["target"].get(field):
            sys.exit(f"embedded IPA manifest disagrees with the targeted build on {field}")
    if embedded_manifest.get("submodules") != target.get("submodules"):
        sys.exit("embedded IPA manifest and targeted build have different recursive submodule revisions")
    embedded_entries = embedded_manifest.get("libraries", [])
    if not isinstance(embedded_entries, list):
        sys.exit("embedded IPA manifest has an invalid library list")
    actual_by_name = {entry["name"]: entry for entry in entries}
    embedded_by_name = {entry.get("name"): entry for entry in embedded_entries if isinstance(entry, dict)}
    if len(embedded_by_name) != len(embedded_entries):
        sys.exit("embedded IPA manifest has duplicate or malformed library entries")
    for name, entry in actual_by_name.items():
        recorded = embedded_by_name.get(name)
        if recorded is None or recorded.get("sha256") != entry["sha256"] or recorded.get("size") != entry["size"]:
            sys.exit(f"embedded IPA manifest does not match the bundled {name} binary")
    replacement_history = embedded_manifest.get("replacements", [])
    if not isinstance(replacement_history, list):
        sys.exit("embedded IPA manifest has an invalid targeted replacement history")
    latest_record = {}
    for record in replacement_history:
        record_name = record.get("name") if isinstance(record, dict) else None
        record_commit = record.get("source_commit") if isinstance(record, dict) else None
        record_hash = record.get("sha256") if isinstance(record, dict) else None
        if not re.fullmatch(r"[A-Za-z0-9_.+-]+\.prx", str(record_name)) or not re.fullmatch(r"[0-9a-f]{40}", str(record_commit)) or not re.fullmatch(r"[0-9a-f]{64}", str(record_hash)):
            sys.exit("embedded IPA manifest contains an invalid targeted replacement provenance record")
        subprocess.run(["git", "-C", str(repository), "cat-file", "-e", f"{record_commit}^{{commit}}"], check=True)
        if record_commit != effective_commit and subprocess.run(["git", "-C", str(repository), "merge-base", "--is-ancestor", effective_commit, record_commit]).returncode != 0:
            sys.exit("embedded replacement revisions do not form a verified fast-forward provenance chain")
        effective_commit = record_commit
        latest_record[record_name] = record
    actual_by_name = {entry["name"]: entry for entry in entries}
    embedded_by_name = {entry.get("name"): entry for entry in embedded_manifest["libraries"]}
    if set(actual_by_name) != set(embedded_by_name):
        sys.exit("embedded IPA manifest library set differs from the bundled PRX files")
    agc_previous_exports = None
    for name, entry in actual_by_name.items():
        recorded = embedded_by_name[name]
        for field in ("sha256", "size", "architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies"):
            if recorded.get(field) != entry.get(field):
                sys.exit(f"embedded IPA manifest {field} does not match the bundled {name} binary")
        recovery = None
        if name == "libSceAgcDriver.prx":
            try:
                recovery, agc_previous_exports = verify_agc_export_recovery(embedded_manifest, recorded, entry, latest_record.get(name))
            except ValueError as exc:
                sys.exit(str(exc))
            if recovery is not None:
                agc_recovery = recovery
        if recorded.get("exports") is not None and recorded.get("exports") != entry.get("exports") and not (recovery is not None and recorded.get("exports") == agc_previous_exports):
            sys.exit(f"embedded IPA manifest exports do not match the bundled {name} binary")
        if name in latest_record and latest_record[name].get("sha256") != entry["sha256"]:
            sys.exit(f"latest embedded replacement record does not match the bundled {name} binary")
        if recorded.get("exports") is not None and recorded.get("exports") == entry.get("exports"):
            entry["exports"] = recorded["exports"]
        elif name != f"{args.library}.prx":
            if recorded.get("exports") is None:
                entry["exports"] = None
    if set(latest_record) - set(actual_by_name):
        sys.exit("embedded replacement history names a PRX missing from the IPA")
    if "export_recoveries" in embedded_manifest and "libSceAgcDriver.prx" not in actual_by_name:
        sys.exit("embedded AGC export recovery metadata has no bundled AGC binary")
else:
    for entry in entries:
        if entry["name"] != f"{args.library}.prx":
            entry["exports"] = None
if effective_commit != target["source_commit"]:
    if subprocess.run(["git", "-C", str(repository), "merge-base", "--is-ancestor", effective_commit, target["source_commit"]]).returncode != 0:
        sys.exit("effective IPA source revision is not an ancestor of the targeted library build")
    if subprocess.run(["git", "-C", str(repository), "diff", "--quiet", effective_commit, target["source_commit"], "--", "3rdparty"]).returncode != 0:
        sys.exit("third-party dependency revisions changed since the effective IPA artifact; use a full compatible library build")
    changed = subprocess.run(["git", "-C", str(repository), "diff", "--name-only", effective_commit, target["source_commit"]], check=True, text=True, stdout=subprocess.PIPE).stdout.splitlines()
    allowed_common = ("tools/ios/", "tools/install-debian13-deps.sh", "docs/", "AGENTS.md", "codemagic.yaml", "CMakeLists.txt", ".gitignore", ".github/workflows/ios-libs.yml")
    if args.library == "libSceAgcDriver":
        allowed_specific = ("core/libs/prx/libSceAgcDriver/", "core/shader/recompiler/Optimization/include/Optimization/ResourceProgram.hpp", "core/libs/prx/libSceAgc/tests/StaticBuffer.cpp")
    else:
        allowed_specific = ("core/libs/prx/libc/src/LocaleSupport.cpp", "core/libs/prx/libc/src/LibcxxLocale.cpp", "core/libs/prx/libc/src/RuneLocale.cpp", "core/libs/prx/libc/src/LibcxxLocaleFacet.cpp", "core/libs/tests/GuestLocale.cpp", "core/libs/CMakeLists.txt", "core/libs/prx/libSceVideoOut/src/VideoOutDriver.cpp", "core/libs/prx/libSceAgcDriver/Execution/src/VulkanDevice.cpp", "core/libs/prx/libSceAgcDriver/Execution/src/PresentationPass.cpp")
    allowed = allowed_common + allowed_specific
    if any(not any(path == prefix or path.startswith(prefix) for prefix in allowed) for path in changed):
        scope = "AGC" if args.library == "libSceAgcDriver" else args.library
        sys.exit(f"source changes since the effective IPA artifact include files outside the {scope} compatibility scope; use a full library and player build")
manifest = dict(embedded_manifest) if embedded_manifest else {}
manifest.update({
    "schema": 1,
    "build_mode": "repacked" if replacement_history or manifest.get("build_mode") == "repacked" else "all",
    "source_commit": args.source_commit,
    "submodules": target["submodules"],
    "target": target["target"],
    "libraries": entries,
})
if not embedded_manifest:
    manifest["source_revision_provenance"] = "operator-supplied Codemagic build revision; binary hashes and Mach-O metadata independently inspected"
if agc_recovery is not None:
    recoveries = list(manifest.get("export_recoveries", []))
    if agc_recovery not in recoveries:
        recoveries.append(agc_recovery)
    manifest["export_recoveries"] = recoveries
if replacement_history or (embedded_manifest and "replacements" in embedded_manifest):
    manifest["replacements"] = replacement_history
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
print(f"Wrote legacy IPA baseline with {len(entries)} inspected PRX binaries: {args.output}")
print("The base commit was supplied from the producing Codemagic run; the old IPA itself does not cryptographically record that revision.")
