import hashlib
import json

AGC_ADDITIVE_EXPORTS = frozenset(("_9M1E1rWbprA", "_B5UaduP2azc"))
AGC_HISTORICAL_EXPORT_SHA256 = "bda2c7177fa13a87567d07a35fe24daac853fe3e0c1f3ac77740278d301fc454"


def verify_agc_export_recovery(manifest, recorded_entry, actual_entry, latest_record):
    recoveries = manifest.get("export_recoveries", [])
    if not isinstance(recoveries, list) or len(recoveries) > 1:
        raise ValueError("manifest has invalid AGC export recovery metadata")
    actual_exports = actual_entry.get("exports")
    recorded_exports = recorded_entry.get("exports")
    actual_hash = actual_entry.get("sha256")
    if recoveries and actual_hash != AGC_HISTORICAL_EXPORT_SHA256:
        raise ValueError("AGC export recovery record does not match the approved binary hash")
    if actual_hash != AGC_HISTORICAL_EXPORT_SHA256:
        return None, None
    if not isinstance(actual_exports, list) or len(actual_exports) != len(set(actual_exports)) or actual_exports != sorted(actual_exports):
        raise ValueError("approved AGC binary does not have a canonical unique export list")
    previous_exports = sorted(set(actual_exports) - AGC_ADDITIVE_EXPORTS)
    if len(actual_exports) != 7289 or len(previous_exports) != 7287 or set(actual_exports) - set(previous_exports) != AGC_ADDITIVE_EXPORTS:
        raise ValueError("approved AGC binary does not have the exact reviewed additive export set")
    if recorded_entry.get("sha256") != actual_hash or recorded_entry.get("size") != actual_entry.get("size"):
        raise ValueError("AGC export recovery requires an exact manifest binary hash and size")
    for field in ("architecture", "platform", "minimum_os", "sdk_version", "install_name", "dependencies"):
        if recorded_entry.get(field) != actual_entry.get(field):
            raise ValueError(f"AGC export recovery requires matching binary {field}")
    if not isinstance(latest_record, dict) or latest_record.get("sha256") != actual_hash:
        if recoveries or recorded_exports != actual_exports:
            raise ValueError("AGC export recovery lacks a matching latest replacement record")
        return None, None
    source_commit = latest_record.get("source_commit")
    if not isinstance(source_commit, str) or len(source_commit) != 40 or any(char not in "0123456789abcdef" for char in source_commit):
        raise ValueError("AGC export recovery lacks a valid source revision in replacement history")
    previous_digest = hashlib.sha256(json.dumps(previous_exports, separators=(",", ":")).encode("utf-8")).hexdigest()
    expected_recovery = {
        "added_exports": sorted(AGC_ADDITIVE_EXPORTS),
        "library": "libSceAgcDriver.prx",
        "previous_export_count": len(previous_exports),
        "previous_exports_sha256": previous_digest,
        "sha256": actual_hash,
        "source_commit": source_commit,
    }
    if recoveries:
        if recoveries != [expected_recovery] or recorded_exports != actual_exports:
            raise ValueError("AGC export recovery metadata is not consistent with the current binary and provenance")
        return expected_recovery, previous_exports
    if recorded_exports == actual_exports:
        return None, None
    if recorded_exports == previous_exports:
        return expected_recovery, previous_exports
    return None, None


def external_baseline_matches(embedded, external, target_library_name, agc_recovery, agc_previous_exports, agc_actual_exports):
    embedded_recoveries = embedded.get("export_recoveries", [])
    external_recoveries = external.get("export_recoveries", [])
    expected_recoveries = list(embedded_recoveries)
    if agc_recovery is not None and agc_recovery not in expected_recoveries:
        expected_recoveries.append(agc_recovery)
    for field in (set(embedded) | set(external)) - {"libraries", "export_recoveries"}:
        if field not in embedded or field not in external or embedded[field] != external[field]:
            return False
    if agc_recovery is not None:
        if external_recoveries != expected_recoveries:
            return False
    elif "export_recoveries" in embedded or "export_recoveries" in external:
        if "export_recoveries" not in embedded or "export_recoveries" not in external or embedded_recoveries != external_recoveries:
            return False
    embedded_entries = embedded.get("libraries", [])
    external_entries = external.get("libraries", [])
    if not isinstance(embedded_entries, list) or not isinstance(external_entries, list):
        return False
    embedded_libraries = {entry.get("name"): entry for entry in embedded_entries if isinstance(entry, dict)}
    external_libraries = {entry.get("name"): entry for entry in external_entries if isinstance(entry, dict)}
    if len(embedded_libraries) != len(embedded_entries) or len(external_libraries) != len(external_entries) or set(embedded_libraries) != set(external_libraries):
        return False
    for name, embedded_entry in embedded_libraries.items():
        external_entry = external_libraries[name]
        if embedded_entry == external_entry:
            continue
        comparable_embedded = dict(embedded_entry)
        comparable_external = dict(external_entry)
        if name == target_library_name and comparable_embedded.get("exports") is None and isinstance(comparable_external.get("exports"), list):
            comparable_embedded["exports"] = comparable_external["exports"]
        if name == "libSceAgcDriver.prx" and agc_recovery is not None:
            if comparable_external.get("exports") != agc_actual_exports or comparable_embedded.get("exports") not in (agc_actual_exports, agc_previous_exports):
                return False
            comparable_embedded["exports"] = comparable_external["exports"]
        if comparable_embedded != comparable_external:
            return False
    return True
