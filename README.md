<p align="center"><img src="docs/assets/branding/recompilex-logo.webp" width="300" alt="RecompileX logo"></p>
<h1 align="center">RecompileX</h1>
<p align="center"><strong>Recompile locally. Play natively.</strong></p>
<p align="center">An experimental native PS5-to-ARM64 game recompilation project targeting iOS, with demonstrated gameplay through LiveContainer and the goal of fully offline, on-device recompilation.</p>

## About

RecompileX builds on AnyPS5 to translate PS5 x86-64 game code into native ARM64 code and run it on iOS through RxPlayer and LiveContainer. Our goal is fully offline, on-device recompilation, with no game uploads, cloud compilation dependency or CPU interpreter backend.

Today, conversion runs locally on a computer; the resulting native game executes on iOS. On-device compilation and packaging remain development objectives.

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

- [x] Native ARM64 game execution on iOS
- [x] First interactive gameplay with audio and controller input
- [ ] Generic display lifecycle fixes and sustained gameplay validation
- [ ] Additional game compatibility and performance improvements
- [ ] On-device extraction, relinking, translation, compilation and packaging
- [ ] Integrated local game library and offline conversion experience

## Documentation

- [Development status](docs/dev/DEVELOPMENT_STATUS.md)
- [Development tasks](docs/dev/DEVELOPMENT_TASKS.md)
- [Recompiler](docs/dev/RECOMPILER.md)
- [Build instructions](docs/dev/BUILD.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Input mapping](docs/user/INPUT_MAPPING.md)
- [Contributing](CONTRIBUTING.md)

## Upstream credits

RecompileX is a fork of [AnyPS5](https://github.com/boykopovar/AnyPS5) by boykopovar and its contributors. Their executable relinking, system library implementations and shader recompilation form the foundation of this project. RecompileX focuses on native ARM64 recompilation, iOS integration and the future on-device workflow. Upstream compatibility and progress statistics are not RecompileX compatibility claims. The original AnyPS5 README and translated versions are preserved in the [upstream documentation archive](docs/upstream/README.md).

## Disclaimer and license

This independent research and interoperability project is not affiliated with Sony or Apple. PlayStation and PS5 are trademarks of Sony Interactive Entertainment. Game screenshots are provided to document compatibility; game rights belong to their respective owners. No game binaries, firmware or cryptographic keys are distributed in this branding package. Users are responsible for lawful acquisition and use of game files.

Licensed under [GNU General Public License version 2 only](LICENSE). Existing upstream copyright and third-party notices must be preserved.
