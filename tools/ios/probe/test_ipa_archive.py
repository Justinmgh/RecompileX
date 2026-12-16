import io
import stat
import subprocess
import sys
import tempfile
import warnings
import zipfile
from pathlib import Path


def make_archive(path, entries, compression=zipfile.ZIP_DEFLATED):
    with warnings.catch_warnings(), zipfile.ZipFile(path, "w", compression=compression) as archive:
        warnings.simplefilter("ignore", UserWarning)
        for name, data, mode in entries:
            info = zipfile.ZipInfo(name)
            info.compress_type = compression
            if mode:
                info.external_attr = mode << 16
            archive.writestr(info, data)


def make_streamed_archive(path, name, data):
    class NonSeekable(io.BytesIO):
        def seekable(self):
            return False

        def seek(self, *args):
            raise io.UnsupportedOperation("not seekable")

    stream = NonSeekable()
    with zipfile.ZipFile(stream, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr(name, data)
    path.write_bytes(stream.getvalue())


def run(host, path, success):
    result = subprocess.run([host, str(path)], capture_output=True, text=True)
    if (result.returncode == 0) != success:
        raise AssertionError(f"unexpected archive result for {path.name}: {result.stdout}{result.stderr}")


def main(host):
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        valid = root / "valid.ipa"
        make_archive(valid, [("Payload/", b"", stat.S_IFDIR | 0o755),
                             ("Payload/RxProbe.app/Info.plist", b"plist", 0),
                             ("Payload/RxProbe.app/RxProbe", b"arm64 executable", stat.S_IFREG | 0o755)])
        run(host, valid, True)
        rewritten = root / "rewritten.ipa"
        result = subprocess.run([host, "rewrite", str(valid), str(rewritten)], capture_output=True, text=True)
        if result.returncode:
            raise AssertionError(f"native ZIP writer failed: {result.stdout}{result.stderr}")
        with zipfile.ZipFile(rewritten) as archive:
            if archive.testzip() is not None or archive.namelist() != ["Payload/", "Payload/RxProbe.app/Info.plist", "Payload/RxProbe.app/RxProbe"]:
                raise AssertionError("native ZIP writer produced an invalid or changed archive")
        descriptor = root / "descriptor.ipa"
        make_streamed_archive(descriptor, "Payload/file", b"data descriptor archive" * 80)
        descriptor_bytes = bytearray(descriptor.read_bytes())
        run(host, descriptor, True)
        local_name_length = int.from_bytes(descriptor_bytes[26:28], "little")
        local_extra_length = int.from_bytes(descriptor_bytes[28:30], "little")
        central = descriptor_bytes.find(b"PK\x01\x02")
        compressed_length = int.from_bytes(descriptor_bytes[central + 20:central + 24], "little")
        data_descriptor = 30 + local_name_length + local_extra_length + compressed_length
        if descriptor_bytes[data_descriptor:data_descriptor + 4] == b"PK\x07\x08":
            data_descriptor += 4
        descriptor_bytes[data_descriptor] ^= 1
        descriptor.write_bytes(descriptor_bytes)
        run(host, descriptor, False)
        for name, entries in (
            ("traversal", [("../escape", b"x", 0)]),
            ("absolute", [("/escape", b"x", 0)]),
            ("empty-segment", [("Payload//file", b"x", 0)]),
            ("symlink", [("Payload/link", b"target", stat.S_IFLNK | 0o777)]),
            ("duplicate", [("Payload/App", b"a", 0), ("payload/app", b"b", 0)]),
            ("file-parent", [("Payload/item", b"a", stat.S_IFREG | 0o644), ("Payload/item/child", b"b", 0)]),
            ("directory-type", [("Payload/directory", b"", stat.S_IFDIR | 0o755)]),
        ):
            archive = root / f"{name}.ipa"
            make_archive(archive, entries)
            run(host, archive, False)
        damaged = root / "crc.ipa"
        make_archive(damaged, [("Payload/file", b"contents" * 100, 0)])
        data = bytearray(damaged.read_bytes())
        local_name = int.from_bytes(data[26:28], "little")
        local_extra = int.from_bytes(data[28:30], "little")
        data[30 + local_name + local_extra] ^= 0x20
        damaged.write_bytes(data)
        run(host, damaged, False)
        empty_crc = root / "empty-crc.ipa"
        make_archive(empty_crc, [("Payload/empty", b"", 0)], compression=zipfile.ZIP_STORED)
        data = bytearray(empty_crc.read_bytes())
        data[14:18] = (1).to_bytes(4, "little")
        central = data.find(b"PK\x01\x02")
        data[central + 16:central + 20] = (1).to_bytes(4, "little")
        empty_crc.write_bytes(data)
        run(host, empty_crc, False)
        encrypted = root / "encrypted.ipa"
        make_archive(encrypted, [("Payload/file", b"data", 0)])
        data = bytearray(encrypted.read_bytes())
        data[6:8] = (1).to_bytes(2, "little")
        central = data.find(b"PK\x01\x02")
        data[central + 8:central + 10] = (1).to_bytes(2, "little")
        encrypted.write_bytes(data)
        run(host, encrypted, False)


if __name__ == "__main__":
    main(sys.argv[1])
