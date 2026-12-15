#!/usr/bin/env python3
import argparse
import copy
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import tempfile
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--ipa", type=pathlib.Path, required=True)
parser.add_argument("--base-manifest", type=pathlib.Path)
parser.add_argument("--target-manifest", type=pathlib.Path, required=True)
parser.add_argument("--replacement", type=pathlib.Path, required=True)
parser.add_argument("--output", type=pathlib.Path, required=True)
parser.add_argument("--repository", type=pathlib.Path, default=pathlib.Path(__file__).resolve().parents[2])
args = parser.parse_args()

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
if target.get("schema") != 1 or target.get("build_mode") != "libSceAgcDriver":
    sys.exit("target manifest must be schema 1 from the libSceAgcDriver-only workflow")
if target.get("target") != {
    "architecture": "arm64",
    "triple": target.get("target", {}).get("triple"),
    "platform": "IOS",
    "deployment_target": target.get("target", {}).get("deployment_target"),
    "sdk_path": target.get("target", {}).get("sdk_path"),
    "sdk_version": target.get("target", {}).get("sdk_version"),
} or target["target"].get("triple") != f"arm64-apple-ios{target['target'].get('deployment_target')}":
    sys.exit("target manifest does not describe native arm64 iPhoneOS")
target_entries = [entry for entry in target.get("libraries", []) if entry.get("name") == "libSceAgcDriver.prx"]
if len(target_entries) != 1:
    sys.exit("target manifest must contain exactly one libSceAgcDriver.prx")
target_entry = target_entries[0]
replacement_bytes = replacement_path.read_bytes()
replacement_hash = hashlib.sha256(replacement_bytes).hexdigest()
if replacement_hash != target_entry.get("sha256") or len(replacement_bytes) != target_entry.get("size"):
    sys.exit("replacement PRX does not match the target manifest hash and size")

base_manifest = None
with zipfile.ZipFile(ipa_path) as archive:
    infos = archive.infolist()
    if len({item.filename for item in infos}) != len(infos):
        sys.exit("input IPA has duplicate member paths")
    if any(item.flag_bits & 1 for item in infos):
        sys.exit("encrypted ZIP members are not supported")
    prx_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/Frameworks/libSceAgcDriver\.prx", item.filename)]
    manifest_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RecompileXBuildManifest\.json", item.filename)]
    game_members = [item for item in infos if item.filename.endswith("/Frameworks/Game.dylib")]
    player_members = [item for item in infos if re.fullmatch(r"Payload/[^/]+\.app/RxPlayer", item.filename)]
    runtime_members = [item for item in infos if item.filename.endswith("/Frameworks/librx_runtime.dylib")]
    moltenvk_members = [item for item in infos if item.filename.endswith("/Frameworks/libMoltenVK.dylib")]
    signature_members = [item for item in infos if re.search(r"/[^/]+\.app/(?:_CodeSignature/|embedded\.mobileprovision)", item.filename)]
    if len(prx_members) != 1 or len(player_members) != 1 or len(runtime_members) != 1 or len(moltenvk_members) != 1:
        sys.exit("IPA must contain exactly one RxPlayer executable, runtime, MoltenVK and libSceAgcDriver PRX")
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

if args.base_manifest:
    external_base = json.loads(args.base_manifest.read_text(encoding="utf-8"))
    if base_manifest and external_base != base_manifest:
        sys.exit("external baseline manifest differs from the one embedded in the IPA")
    base_manifest = external_base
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
if base_manifest.get("submodules") != target.get("submodules"):
    sys.exit("baseline and targeted build have different recursive submodule revisions")
base_entries = [entry for entry in base_manifest.get("libraries", []) if entry.get("name") == "libSceAgcDriver.prx"]
if len(base_entries) != 1:
    sys.exit("baseline manifest must contain exactly one libSceAgcDriver.prx")
base_entry = base_entries[0]
if hashlib.sha256(base_bytes).hexdigest() != base_entry.get("sha256"):
    sys.exit("the IPA's current libSceAgcDriver.prx does not match the baseline artifact manifest")
if base_manifest.get("source_commit") != target.get("source_commit"):
    repository = str(args.repository.resolve())
    git_check = subprocess.run(["git", "-C", repository, "merge-base", "--is-ancestor", base_manifest["source_commit"], target["source_commit"]], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if git_check.returncode != 0:
        sys.exit("target source revision is not a descendant of the baseline artifact revision in the local repository")
    if subprocess.run(["git", "-C", repository, "diff", "--quiet", base_manifest["source_commit"], target["source_commit"], "--", "3rdparty"]).returncode != 0:
        sys.exit("third-party dependency revisions changed since the baseline; a partial library replacement is unsafe")
    changed = subprocess.run(["git", "-C", repository, "diff", "--name-only", base_manifest["source_commit"], target["source_commit"]], check=True, text=True, stdout=subprocess.PIPE).stdout.splitlines()
    allowed = ("core/libs/prx/libSceAgcDriver/", "tools/ios/", "docs/", "AGENTS.md", "codemagic.yaml", "CMakeLists.txt", ".github/workflows/ios-libs.yml")
    if any(not any(path == prefix or path.startswith(prefix) for prefix in allowed) for path in changed):
        sys.exit("source changes since the baseline include files outside the AGC library/build tooling; use a full compatible build")

metadata = []
for label, binary in (("baseline", base_bytes), ("target", replacement_bytes)):
    staged_file = tempfile.NamedTemporaryFile(prefix=f"recompilex-{label}-", suffix=".prx", delete=False)
    staged = pathlib.Path(staged_file.name)
    staged_file.write(binary)
    staged_file.close()
    try:
        archs = subprocess.run(["xcrun", "lipo", "-archs", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().split()
        build_info = subprocess.run(["xcrun", "vtool", "-show-build", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip()
        minos_match = re.search(r"(?im)^\s*minos\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
        sdk_match = re.search(r"(?im)^\s*sdk\s+([0-9]+(?:\.[0-9]+){1,2})\s*$", build_info)
        if archs != ["arm64"] or not re.search(r"(?im)^\s*platform\s+IOS\s*$", build_info) or not minos_match or not sdk_match:
            sys.exit(f"{label} PRX is not a verifiable arm64 iPhoneOS binary")
        id_lines = subprocess.run(["xcrun", "otool", "-D", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()
        install_name = id_lines[1].strip() if len(id_lines) > 1 else ""
        if not install_name:
            sys.exit(f"{label} PRX has no Mach-O install name")
        load_lines = subprocess.run(["xcrun", "otool", "-L", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()[1:]
        deps = sorted({match.group(1) for line in load_lines if (match := re.match(r"\s*(\S+)\s+\(compatibility version", line)) and match.group(1) != install_name})
        symbol_lines = subprocess.run(["xcrun", "nm", "-gU", str(staged)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.strip().splitlines()
        exports = sorted({line.split()[-1] for line in symbol_lines if line.split()})
        metadata.append({"architecture": archs, "platform": "IOS", "minimum_os": minos_match.group(1), "sdk_version": sdk_match.group(1), "install_name": install_name, "dependencies": deps, "exports": exports})
    finally:
        staged.unlink(missing_ok=True)
for field in ("architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies", "exports"):
    if metadata[0][field] != metadata[1][field]:
        sys.exit(f"replacement changes libSceAgcDriver {field}; refusing incompatible IPA replacement")
for manifest_entry, observed, label in ((base_entry, metadata[0], "baseline"), (target_entry, metadata[1], "target")):
    for field in ("architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies", "exports"):
        if manifest_entry.get(field) != observed[field]:
            sys.exit(f"{label} binary {field} differs from its build manifest")
if metadata[1]["minimum_os"] != target["target"]["deployment_target"]:
    sys.exit("replacement PRX minimum OS does not match the requested deployment target")

manifest_path = prx_members[0].filename.rsplit("/Frameworks/", 1)[0] + "/RecompileXBuildManifest.json"
replacement_record = {
    "name": "libSceAgcDriver.prx",
    "source_commit": target["source_commit"],
    "sha256": replacement_hash,
}
updated_manifest = copy.deepcopy(base_manifest)
updated_manifest["build_mode"] = "repacked"
updated_manifest["replacements"] = list(updated_manifest.get("replacements", [])) + [replacement_record]
for entry in updated_manifest.get("libraries", []):
    if entry.get("name") == "libSceAgcDriver.prx":
        entry["sha256"] = replacement_hash
        entry["size"] = len(replacement_bytes)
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
print(f"Verified arm64 iPhoneOS {metadata[1]['minimum_os']}, exports, dependencies and install name against the baseline PRX")
print(f"Verified ZIP integrity and byte identity for {len(infos) - 1 - (1 if manifest_members else 0)} unchanged IPA members")
