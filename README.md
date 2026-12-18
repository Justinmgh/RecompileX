<p align="center"><img src="docs/assets/branding/recompilex-logo.webp" width="300" alt="RecompileX logo"></p>
<h1 align="center">RecompileX</h1>
<p align="center"><strong>Recompile locally. Play natively.</strong></p>
<p align="center">An experimental native PS5-to-ARM64 game recompilation project targeting iOS that can convert a game entirely on the iPhone, with demonstrated gameplay through LiveContainer.</p>

## About

RecompileX builds on AnyPS5 to translate PS5 x86-64 game code into native ARM64 code and run it on iOS through RxPlayer and LiveContainer. Our goal is fully offline, on-device recompilation, with no game uploads, cloud compilation dependency or CPU interpreter backend.

Games can be converted on the iPhone itself or on a computer, and the resulting native game runs on iOS. On December 17, 2026 an iPhone converted Dreaming Sarah from its original game files offline in 27 minutes, with no computer involved, and the converted game was played with graphics, audio and a controller. Its game code is byte-identical to the desktop build.

## Get started

RecompileX converts a PS5 game you own into a native iPhone app. Your files stay on your device; RecompileX does not decrypt, download or share games.

- **[Download the preview](https://github.com/icbto09/RecompileX/releases)**: the converter app and the player for iPhone. This first release makes one app per converted game.
- **[Convert and play a game on your iPhone](docs/user/IOS-PLAY.md)**: no computer needed.
- **[Convert a game on a PC](docs/user/PC-CONVERT.md)**: Linux, or Windows with WSL.

## First playable title — Dreaming Sarah

On December 15, 2026, physical iPhone Duo testing demonstrated interactive gameplay, graphics, music, sound effects and GameSir G8+ controller input through LiveContainer.

![Dreaming Sarah gameplay](docs/assets/gameplay/dreaming-sarah-gameplay.webp)
![Dreaming Sarah main menu](docs/assets/gameplay/dreaming-sarah-menu.png)

| Title | Graphics | Audio | Controller | Status |
| --- | --- | --- | --- | --- |
| Dreaming Sarah (PPSA02929) | Working | Working | Working | Playable in tested scenes |

Known issue: launching with the device unfolded may produce a black screen with audio. Launching closed in landscape before unfolding works in physical testing. Full playthrough, save/load persistence and broader compatibility remain to be validated.

## Architecture

```text
Local PS5 game files
  -> AnyPS5-derived relinker
  -> Static x86-64 to C++ translation
  -> Native ARM64 compilation and linking
  -> Game.dylib + native system libraries
  -> RxPlayer / LiveContainer
  -> Vulkan / MoltenVK / Metal presentation
```

## Roadmap

Each step is checked on a physical iPhone before it is marked done; dates show when the result was confirmed.

- [x] Native ARM64 game execution on iOS, first rendered frame (December 15, 2026)
- [x] First interactive gameplay with audio and controller input (December 15, 2026)
- [x] Phase A: native code generated on the iPhone, packaged and run natively, including in Airplane Mode (December 16, 2026)
- [x] Phase B: game packaging on the iPhone (December 16, 2026)
- [x] Phase C: clang and LLD on the iPhone, byte-identical to the desktop build (December 17, 2026)
- [x] Phase D: whole-game conversion on the iPhone, 27 minutes for Dreaming Sarah (December 17, 2026)
- [x] Offline conversion from game files to gameplay, end to end on the iPhone (December 17, 2026, 2:03 PM PST)
- [x] Game library with RecompileX menus; a second title, Mortal Kombat: Legacy Kollection, converted on the iPhone (December 18, 2026)
- [ ] In-game menu with a diagnostics overlay and quit to library (built, phone test in progress)
- [ ] On-screen controls
- [ ] Generic display lifecycle fixes and sustained gameplay validation
- [ ] Additional game compatibility and performance improvements

## Documentation

- [Convert and play on your iPhone](docs/user/IOS-PLAY.md)
- [Convert on a PC](docs/user/PC-CONVERT.md)
- [Development status](docs/dev/DEVELOPMENT_STATUS.md)
- [Development tasks](docs/dev/DEVELOPMENT_TASKS.md)
- [Recompiler](docs/dev/RECOMPILER.md)
- [iOS port and on-device conversion](docs/dev/IOS.md)
- [Build instructions](docs/dev/BUILD.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Input mapping](docs/user/INPUT_MAPPING.md)
- [Contributing](CONTRIBUTING.md)

## Upstream credits

RecompileX is a fork of [AnyPS5](https://github.com/boykopovar/AnyPS5) by boykopovar and its contributors. Their executable relinking, system library implementations and shader recompilation form the foundation of this project. RecompileX focuses on native ARM64 recompilation, iOS integration and the future on-device workflow. Upstream compatibility and progress statistics are not RecompileX compatibility claims. The original AnyPS5 README and translated versions are preserved in the [upstream documentation archive](docs/upstream/README.md).

## Disclaimer and license

This independent research and interoperability project is not affiliated with Sony or Apple. PlayStation and PS5 are trademarks of Sony Interactive Entertainment. Game screenshots are provided to document compatibility; game rights belong to their respective owners. No game binaries, firmware or cryptographic keys are distributed in this branding package. Users are responsible for lawful acquisition and use of game files.

Licensed under [GNU General Public License version 2 only](LICENSE). Existing upstream copyright and third-party notices must be preserved.
