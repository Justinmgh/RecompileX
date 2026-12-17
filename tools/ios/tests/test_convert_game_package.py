import json
import pathlib
import sys
import tempfile
import zipfile

root = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/ios"))
import convert_game


def player(path, library):
    with zipfile.ZipFile(path, "w") as archive:
        archive.writestr("Payload/", b"")
        archive.writestr("Payload/RxPlayer.app/RxPlayer", b"player")
        archive.writestr("Payload/RxPlayer.app/Frameworks/libc.prx", b"libc")
        if library:
            archive.writestr("Payload/RxPlayer.app/RecompileXLibrary.json", b'{"format":1}\n')


def members(path):
    with zipfile.ZipFile(path) as archive:
        return {name: archive.read(name) for name in archive.namelist() if not name.endswith("/")}


with tempfile.TemporaryDirectory(prefix="recompilex-convert-test-") as temporary:
    work = pathlib.Path(temporary)
    game = work / "Game Folder"
    (game / "sce_sys").mkdir(parents=True)
    (game / "sce_sys/param.json").write_text(json.dumps({"titleId": "PPSA00001", "localizedParameters": {
        "defaultLanguage": "en-US", "ja-JP": {"titleName": "Japanese"}, "en-US": {"titleName": "Sample Title"}}}))
    assert convert_game.title_name(game, "fallback") == "Sample Title"
    assert convert_game.title_name(work, "fallback") == "fallback"
    assert convert_game.library_title_id("PPSA00001")
    assert not convert_game.library_title_id("Game Folder")
    library = work / "Game.dylib"
    library.write_bytes(b"first game")

    player(work / "library.ipa", True)
    first = work / "first"
    first.mkdir()
    result = convert_game.package(work / "library.ipa", library, first, "PPSA00001", "Sample Title")
    assert result.name == "RecompileX-Player.ipa"
    content = members(result)
    assert content["Payload/RxPlayer.app/Frameworks/Game-PPSA00001.dylib"] == b"first game"
    assert "Payload/RxPlayer.app/Frameworks/Game.dylib" not in content
    metadata = json.loads(content["Payload/RxPlayer.app/RxGame-PPSA00001.json"])
    assert metadata == {"titleId": "PPSA00001", "title": "Sample Title", "library": "Game-PPSA00001.dylib"}

    library.write_bytes(b"second game")
    second = work / "second"
    second.mkdir()
    combined = convert_game.package(result, library, second, "PPSA00002", "Another")
    content = members(combined)
    assert content["Payload/RxPlayer.app/Frameworks/Game-PPSA00001.dylib"] == b"first game"
    assert content["Payload/RxPlayer.app/Frameworks/Game-PPSA00002.dylib"] == b"second game"
    assert content["Payload/RxPlayer.app/Frameworks/libc.prx"] == b"libc"

    player(work / "legacy.ipa", False)
    legacy = work / "legacy"
    legacy.mkdir()
    single = convert_game.package(work / "legacy.ipa", library, legacy, "PPSA00002", "Another")
    assert single.name == "PPSA00002.ipa"
    content = members(single)
    assert content["Payload/RxPlayer.app/Frameworks/Game.dylib"] == b"second game"
    assert not any(name.startswith("Payload/RxPlayer.app/RxGame-") for name in content)

    with zipfile.ZipFile(work / "unsafe.ipa", "w") as archive:
        archive.writestr("Payload/RxPlayer.app/RxPlayer", b"player")
        archive.writestr("../escape", b"x")
    try:
        convert_game.package(work / "unsafe.ipa", library, legacy, "PPSA00002", "Another")
    except SystemExit as error:
        assert "unsafe" in str(error)
    else:
        raise AssertionError("an unsafe player archive was accepted")

print("convert_game packaging: library, combined library, legacy and unsafe archive cases passed")
