#!/usr/bin/env python3
import argparse
import copy
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import zipfile
from macho_inspect import MachOError, inspect
from submodule_status import submodules_compatible
from ipa_compatibility import AGC_ADDITIVE_EXPORTS, LIBC_ADDITIVE_EXPORTS, verify_agc_export_recovery, external_baseline_matches

parser = argparse.ArgumentParser()
parser.add_argument("--ipa", type=pathlib.Path, required=True)
parser.add_argument("--base-manifest", type=pathlib.Path)
parser.add_argument("--target-manifest", type=pathlib.Path, required=True)
parser.add_argument("--library", choices=("libSceAgcDriver", "libc", "libSceNpManager"), default="libSceAgcDriver")
parser.add_argument("--replacement", type=pathlib.Path, required=True)
parser.add_argument("--output", type=pathlib.Path, required=True)
parser.add_argument("--repository", type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[2])
args = parser.parse_args()


def optional_gitlink_at(repository, commit, path):
    tree = subprocess.run(["git", "-C", repository, "ls-tree", commit, "--", path], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if tree.returncode != 0 or not re.fullmatch(rf"160000 commit [0-9a-f]{{40}}\t{re.escape(path)}\n?", tree.stdout):
        return False
    sections = subprocess.run(["git", "-C", repository, "config", "--blob", f"{commit}:.gitmodules", "--get-regexp", r"^submodule\..*\.path$"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    for line in sections.stdout.splitlines():
        key, configured = line.split(None, 1)
        if configured == path:
            update = subprocess.run(["git", "-C", repository, "config", "--blob", f"{commit}:.gitmodules", "--get", f"{key[:-len('.path')]}.update"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            return update.stdout.strip() == "none"
    return False

ipa_path = args.ipa.resolve()
output_path = args.output.resolve()
replacement_path = args.replacement.resolve()
if not ipa_path.is_file() or not replacement_path.is_file() or not args.target_manifest.is_file():
    sys.exit("the IPA, target manifest and replacement PRX must all exist")
if ipa_path == output_path or replacement_path == output_path:
    sys.exit("output must be a new file, separate from the input IPA and replacement PRX")
if not zipfile.is_zipfile(ipa_path):
    sys.exit(f"input is not a ZIP/IPA archive: {ipa_path}")

target = json.loads(args.target_manifest.read_text(encoding="utf-8"))
if target.get("schema") != 1 or target.get("build_mode") != args.library:
    sys.exit(f"target manifest must be schema 1 from the {args.library}-only workflow")
if target.get("target") != {
    "architecture": "arm64",
    "triple": target.get("target", {}).get("triple"),
    "platform": "IOS",
    "deployment_target": target.get("target", {}).get("deployment_target"),
    "sdk_path": target.get("target", {}).get("sdk_path"),
    "sdk_version": target.get("target", {}).get("sdk_version"),
} or target["target"].get("triple") != f"arm64-apple-ios{target['target'].get('deployment_target')}":
    sys.exit("target manifest does not describe native arm64 iPhoneOS")
library_name = f"{args.library}.prx"
target_entries = [entry for entry in target.get("libraries", []) if entry.get("name") == library_name]
if len(target_entries) != 1:
    sys.exit(f"target manifest must contain exactly one {library_name}")
target_entry = target_entries[0]
replacement_bytes = replacement_path.read_bytes()
replacement_hash = hashlib.sha256(replacement_bytes).hexdigest()
if replacement_hash != target_entry.get("sha256") or len(replacement_bytes) != target_entry.get("size"):
    sys.exit(f"replacement {library_name} does not match the target manifest hash and size")

base_manifest = None
with zipfile.ZipFile(ipa_path) as archive:
    infos = archive.infolist()
    if len({item.filename for item in infos}) != len(infos):
        sys.exit("input IPA has duplicate member paths")
    if any(item.flag_bits & 1 for item in infos):
        sys.exit("encrypted ZIP members are not supported")
    library_pattern = re.compile(rf"Payload/[^/]+\.app/Frameworks/{re.escape(library_name)}")
    prx_members = [item for item in infos if library_pattern.fullmatch(item.filename)]
    manifest_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RecompileXBuildManifest\.json", item.filename)]
    game_members = [item for item in infos if item.filename.endswith("/Frameworks/Game.dylib")]
    player_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RxPlayer", item.filename)]
    runtime_members = [item for item in infos if item.filename.endswith("/Frameworks/librx_runtime.dylib")]
    moltenvk_members = [item for item in infos if item.filename.endswith("/Frameworks/libMoltenVK.dylib")]
    signature_members = [item for item in infos if re.search(r"/[^/]+\.app/(?:_CodeSignature/|embedded\.mobileprovision)", item.filename)]
    if len(prx_members) != 1 or len(player_members) != 1 or len(runtime_members) != 1 or len(moltenvk_members) != 1:
        sys.exit(f"IPA must contain exactly one RxPlayer executable, runtime, MoltenVK and {library_name}")
    if len(game_members) != 1:
        sys.exit("title IPA must contain exactly one Frameworks/Game.dylib")
    if signature_members:
        sys.exit("input IPA contains signing material; replace the PRX only in the unsigned build artifact before LiveContainer signing")
    base_member = prx_members[0]
    base_bytes = archive.read(base_member)
    if manifest_members:
        if len(manifest_members) != 1:
            sys.exit("IPA contains multiple embedded RecompileX build manifests")
        base_manifest = json.loads(archive.read(manifest_members[0]))
    agc_pattern = re.compile(r"Payload/[^/]+\.app/Frameworks/libSceAgcDriver\.prx")
    agc_members = [item for item in infos if agc_pattern.fullmatch(item.filename)]
    agc_bytes = archive.read(agc_members[0]) if len(agc_members) == 1 else None

agc_recovery = None
agc_previous_exports = None
agc_actual_exports = None
if base_manifest:
    if not isinstance(base_manifest, dict):
        sys.exit("embedded IPA manifest must be a JSON object")
    embedded_libraries = base_manifest.get("libraries", [])
    if not isinstance(embedded_libraries, list):
        sys.exit("embedded IPA manifest has an invalid library list")
    embedded_agc_entries = [entry for entry in embedded_libraries if isinstance(entry, dict) and entry.get("name") == "libSceAgcDriver.prx"]
    embedded_history = base_manifest.get("replacements", [])
    if not isinstance(embedded_history, list):
        sys.exit("embedded IPA manifest has an invalid targeted replacement history")
    embedded_agc_record = next((record for record in reversed(embedded_history) if isinstance(record, dict) and record.get("name") == "libSceAgcDriver.prx"), None)
    if len(embedded_agc_entries) == 1 and agc_bytes is not None:
        try:
            agc_slices = inspect(agc_bytes)
        except MachOError as exc:
            sys.exit(f"bundled AGC PRX is not a valid Mach-O binary: {exc}")
        if len(agc_slices) != 1 or agc_slices[0]["architecture"] != "arm64":
            sys.exit("bundled AGC PRX is not a single-architecture arm64 binary")
        agc_info = agc_slices[0]
        agc_info["architecture"] = [agc_info["architecture"]]
        agc_actual_exports = agc_info["exports"]
        agc_actual_entry = {"name": "libSceAgcDriver.prx", "sha256": hashlib.sha256(agc_bytes).hexdigest(), "size": len(agc_bytes), **agc_info}
        try:
            agc_recovery, agc_previous_exports = verify_agc_export_recovery(base_manifest, embedded_agc_entries[0], agc_actual_entry, embedded_agc_record)
        except ValueError as exc:
            sys.exit(str(exc))
        if agc_recovery is not None and embedded_agc_entries[0].get("exports") != agc_actual_exports and not args.base_manifest:
            sys.exit("generate a verified baseline before replacing libc to recover stale AGC export metadata")
    elif "export_recoveries" in base_manifest:
        sys.exit("embedded AGC export recovery metadata has no matching bundled AGC binary and manifest entry")

if args.base_manifest:
    external_base = json.loads(args.base_manifest.read_text(encoding="utf-8"))
    if not isinstance(external_base, dict):
        sys.exit("external baseline manifest must be a JSON object")
    if base_manifest and (external_base != base_manifest or agc_recovery is not None):
        if not external_baseline_matches(base_manifest, external_base, library_name, agc_recovery, agc_previous_exports, agc_actual_exports):
            sys.exit("external baseline manifest differs from the one embedded in the IPA")
    if not base_manifest and "export_recoveries" in external_base:
        sys.exit("historical AGC export recovery requires the original embedded manifest and verified replacement history")
    base_manifest = external_base
if not isinstance(base_manifest, dict):
    sys.exit("base IPA manifest must be a JSON object")
if not base_manifest:
    sys.exit("base IPA has no source manifest; provide --base-manifest from the exact full-library artifact used to build this IPA")
if base_manifest.get("schema") != 1 or base_manifest.get("build_mode") not in ("all", "repacked"):
    sys.exit("baseline manifest must be schema 1 from a full or previously repacked iOS library build")
if not re.fullmatch(r"[0-9a-f]{40}", str(base_manifest.get("source_commit", ""))) or not re.fullmatch(r"[0-9a-f]{40}", str(target.get("source_commit", ""))):
    sys.exit("baseline and target manifests must contain full source commit SHAs")
base_target = base_manifest.get("target", {})
for field in ("architecture", "triple", "platform", "deployment_target", "sdk_version"):
    if base_target.get(field) != target["target"].get(field):
        sys.exit(f"baseline and targeted build disagree on target {field}: {base_target.get(field)} vs {target['target'].get(field)}")
if not isinstance(base_manifest.get("submodules"), list) or not isinstance(target.get("submodules"), list) or not submodules_compatible(base_manifest["submodules"], target["submodules"], args.repository):
    sys.exit("baseline and targeted build have different recursive submodule revisions")
effective_commit = base_manifest["source_commit"]
latest_records = {}
replacement_history = base_manifest.get("replacements", [])
if not isinstance(replacement_history, list):
    sys.exit("baseline manifest has an invalid targeted replacement history")
for record in replacement_history:
    record_name = record.get("name")
    record_commit = record.get("source_commit")
    record_hash = record.get("sha256")
    if not re.fullmatch(r"[A-Za-z0-9_.+-]+\.prx", str(record_name)) or not re.fullmatch(r"[0-9a-f]{40}", str(record_commit)) or not re.fullmatch(r"[0-9a-f]{64}", str(record_hash)):
        sys.exit("baseline manifest contains an invalid targeted replacement provenance record")
    subprocess.run(["git", "-C", str(args.repository.resolve()), "cat-file", "-e", f"{record_commit}^{{commit}}"], check=True)
    if record_commit != effective_commit and subprocess.run(["git", "-C", str(args.repository.resolve()), "merge-base", "--is-ancestor", effective_commit, record_commit], stdout=subprocess.PIPE, stderr=subprocess.PIPE).returncode != 0:
        sys.exit("baseline replacement revisions do not form a verified fast-forward provenance chain")
    effective_commit = record_commit
    latest_records[record_name] = record
for record_name, record in latest_records.items():
    recorded_entries = [entry for entry in base_manifest.get("libraries", []) if entry.get("name") == record_name]
    recorded_members = [item for item in infos if re.fullmatch(rf"Payload/[^/]+\.app/Frameworks/{re.escape(record_name)}", item.filename)]
    if len(recorded_entries) != 1 or recorded_entries[0].get("sha256") != record["sha256"]:
        sys.exit(f"latest baseline replacement record does not match its {record_name} manifest entry")
    if len(recorded_members) != 1:
        sys.exit(f"IPA does not contain exactly one recorded {record_name} replacement")
    with zipfile.ZipFile(ipa_path) as archive:
        if hashlib.sha256(archive.read(recorded_members[0])).hexdigest() != record["sha256"]:
            sys.exit(f"IPA binary does not match its latest recorded {record_name} replacement hash")
base_entries = [entry for entry in base_manifest.get("libraries", []) if entry.get("name") == library_name]
if len(base_entries) != 1:
    sys.exit(f"baseline manifest must contain exactly one {library_name}")
base_entry = base_entries[0]
if hashlib.sha256(base_bytes).hexdigest() != base_entry.get("sha256"):
    sys.exit(f"the IPA's current {library_name} does not match the baseline artifact manifest")
if effective_commit != target.get("source_commit"):
    repository = str(args.repository.resolve())
    git_check = subprocess.run(["git", "-C", repository, "merge-base", "--is-ancestor", effective_commit, target["source_commit"]], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if git_check.returncode != 0:
        sys.exit("target source revision is not a descendant of the effective IPA artifact revision in the local repository")
    changed = subprocess.run(["git", "-C", repository, "diff", "--name-only", effective_commit, target["source_commit"], "--", "3rdparty"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if changed.returncode != 0 or any(not optional_gitlink_at(repository, target["source_commit"], path) for path in changed.stdout.splitlines()):
        sys.exit("third-party dependency revisions changed since the baseline; a partial library replacement is unsafe")
    changed = [path for path in subprocess.run(["git", "-C", repository, "diff", "--name-only", effective_commit, target["source_commit"]], check=True, text=True, stdout=subprocess.PIPE).stdout.splitlines() if not optional_gitlink_at(repository, target["source_commit"], path)]
    allowed_common = ("tools/", "docs/", "website/", "README.md", "AGENTS.md", "codemagic.yaml", "CMakeLists.txt", ".gitignore", ".gitmodules", ".github/workflows/",
        "core/recompiler/player/", "core/recompiler/tests/", "core/recompiler/src/Translator.", "core/recompiler/src/GuestImage.", "core/recompiler/src/main.cpp", "core/recompiler/CMakeLists.txt")
    if args.library == "libSceNpManager":
        allowed_specific = ("core/libs/prx/libSceNpManager/", "core/libs/tests/GuestNpManager.cpp", "core/libs/tests/GuestNpReachability.cpp")
    elif args.library == "libSceAgcDriver":
        allowed_specific = ("core/libs/prx/libSceAgcDriver/", "core/shader/recompiler/Optimization/include/Optimization/ResourceProgram.hpp", "core/libs/prx/libSceAgc/tests/StaticBuffer.cpp")
    else:
        allowed_specific = ("core/libs/prx/libc/src/LocaleSupport.cpp", "core/libs/prx/libc/src/LibcxxLocale.cpp", "core/libs/prx/libc/src/RuneLocale.cpp", "core/libs/prx/libc/src/LibcxxLocaleFacet.cpp", "core/libs/tests/GuestLocale.cpp", "core/libs/CMakeLists.txt", "core/libs/prx/libSceVideoOut/src/VideoOutDriver.cpp", "core/libs/prx/libSceAgcDriver/Execution/src/VulkanDevice.cpp", "core/libs/prx/libSceAgcDriver/Execution/src/PresentationPass.cpp",
            "core/libs/prx/libc/src/Time.cpp", "core/libs/prx/libc/src/TimeExtras.cpp", "core/libs/prx/libc/src/Strptime.cpp", "core/libs/prx/libc/include/GuestTime.hpp",
            "core/libs/prx/libSceNKWebKit/src/WtfTime.cpp", "core/libs/prx/libSceNKWebKit/tests/JscDateParsing.cpp", "core/libs/tests/GuestMktime.cpp", "core/libs/tests/GuestNKWebKitDates.cpp",
            "core/libs/tests/GuestStrptime.cpp", "core/libs/tests/GuestTimeConversion.cpp", "core/libs/tests/GuestTimeExtras.cpp", "core/recompiler/include/rx/")
    allowed = allowed_common + allowed_specific
    if any(not any(path == prefix or path.startswith(prefix) for prefix in allowed) for path in changed):
        scope = "AGC" if args.library == "libSceAgcDriver" else args.library
        sys.exit(f"source changes since the baseline include files outside the {scope} compatibility scope; use a full compatible build")

metadata = []
for label, binary in (("baseline", base_bytes), ("target", replacement_bytes)):
    try:
        slices = inspect(binary)
    except MachOError as exc:
        sys.exit(f"{label} PRX is not a valid Mach-O binary: {exc}")
    if len(slices) != 1 or slices[0]["architecture"] != "arm64":
        sys.exit(f"{label} PRX is not a single-architecture arm64 binary")
    info = slices[0]
    if info["platform"] != "IOS" or not info["minimum_os"] or not info["sdk_version"]:
        sys.exit(f"{label} PRX is not a verifiable arm64 iPhoneOS binary")
    if not info["install_name"]:
        sys.exit(f"{label} PRX has no Mach-O install name")
    info["architecture"] = [info["architecture"]]
    metadata.append(info)
for field in ("architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies"):
    if metadata[0][field] != metadata[1][field]:
        sys.exit(f"replacement changes {args.library} {field}; refusing incompatible IPA replacement")
baseline_exports = set(metadata[0]["exports"])
target_exports = set(metadata[1]["exports"])
removed_exports = baseline_exports - target_exports
added_exports = target_exports - baseline_exports
if removed_exports:
    sys.exit(f"replacement removes or renames {args.library} exports; refusing incompatible IPA replacement")
if args.library == "libSceAgcDriver" and not added_exports.issubset(AGC_ADDITIVE_EXPORTS):
    unexpected_exports = ", ".join(sorted(added_exports - AGC_ADDITIVE_EXPORTS))
    sys.exit(f"replacement adds unapproved {args.library} exports; refusing incompatible IPA replacement: {unexpected_exports}")
if args.library == "libSceNpManager" and added_exports:
    sys.exit(f"replacement adds {args.library} exports; refusing incompatible IPA replacement: {', '.join(sorted(added_exports))}")
if args.library == "libc" and not added_exports.issubset(LIBC_ADDITIVE_EXPORTS):
    unexpected_exports = ", ".join(sorted(added_exports - LIBC_ADDITIVE_EXPORTS))
    sys.exit(f"replacement adds {args.library} exports; refusing incompatible IPA replacement: {unexpected_exports}")
for manifest_entry, observed, label in ((base_entry, metadata[0], "baseline"), (target_entry, metadata[1], "target")):
    for field in ("architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies"):
        if manifest_entry.get(field) != observed[field]:
            sys.exit(f"{label} binary {field} differs from its build manifest")
    if manifest_entry.get("exports") is not None and manifest_entry.get("exports") != observed["exports"]:
        sys.exit(f"{label} binary exports differs from its build manifest")
    if label == "target" and manifest_entry.get("exports") != observed["exports"]:
        sys.exit("target binary exports are not fully recorded in its build manifest")
if metadata[1]["minimum_os"] != target["target"]["deployment_target"]:
    sys.exit(f"replacement {library_name} minimum OS does not match the requested deployment target")

manifest_path = prx_members[0].filename.rsplit("/Frameworks/", 1)[0] + "/RecompileXBuildManifest.json"
replacement_record = {
    "name": library_name,
    "source_commit": target["source_commit"],
    "sha256": replacement_hash,
}
updated_manifest = copy.deepcopy(base_manifest)
updated_manifest["build_mode"] = "repacked"
updated_manifest["replacements"] = list(updated_manifest.get("replacements", [])) + [replacement_record]
for entry in updated_manifest.get("libraries", []):
    if entry.get("name") == library_name:
        entry["sha256"] = replacement_hash
        entry["size"] = len(replacement_bytes)
        entry["exports"] = metadata[1]["exports"]
manifest_bytes = (json.dumps(updated_manifest, indent=2, sort_keys=True) + "\n").encode("utf-8")

output_path.parent.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(ipa_path) as source, zipfile.ZipFile(output_path, "w") as destination:
    manifest_written = False
    for item in source.infolist():
        info = copy.copy(item)
        if item.filename == manifest_path:
            content = manifest_bytes
            manifest_written = True
        elif item.filename == base_member.filename:
            content = replacement_bytes
        else:
            content = source.read(item)
        destination.writestr(info, content, compress_type=item.compress_type)
    if not manifest_written:
        info = zipfile.ZipInfo(manifest_path)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o100644 << 16
        destination.writestr(info, manifest_bytes)
with zipfile.ZipFile(ipa_path) as source, zipfile.ZipFile(output_path) as result:
    corrupt = result.testzip()
    if corrupt is not None:
        output_path.unlink(missing_ok=True)
        sys.exit(f"repacked IPA failed ZIP integrity validation at {corrupt}")
    for item in infos:
        if item.filename in (base_member.filename, manifest_path):
            continue
        if result.read(item.filename) != source.read(item.filename):
            output_path.unlink(missing_ok=True)
            sys.exit(f"repacked IPA changed an unexpected member: {item.filename}")
    if hashlib.sha256(result.read(base_member.filename)).hexdigest() != replacement_hash:
        output_path.unlink(missing_ok=True)
        sys.exit("repacked IPA does not contain the exact replacement PRX bytes")
    if result.read(manifest_path) != manifest_bytes:
        output_path.unlink(missing_ok=True)
        sys.exit("repacked IPA does not contain the updated build provenance manifest")
print(f"Replaced {base_member.filename} in {output_path}")
print(f"Verified arm64 iPhoneOS {metadata[1]['minimum_os']}, exports, dependencies and install name against the baseline {library_name}")
print(f"Verified ZIP integrity and byte identity for {len(infos) - 1 - (1 if manifest_members else 0)} unchanged IPA members")
