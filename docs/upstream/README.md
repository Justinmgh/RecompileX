> Archived from the AnyPS5 upstream README. Its translated pages are preserved in [upstream translations](translations/). Relative links have been updated for this archive location.

**English** | [Português (Brasil)](translations/README.pt-BR.md) | [Español](translations/README.es.md) | [Català](translations/README.ca.md) | [Français](translations/README.fr.md) | [Italiano](translations/README.it.md) | [简体中文](translations/README.zh-CN.md) | [Русский](translations/README.ru.md) | [Bahasa Indonesia](translations/README.id.md) | [Polski](translations/README.pl.md) | [日本語](translations/README.ja.md) | [தமிழ்](translations/README.ta.md) | [العربية](translations/README.ar.md) | [Ελληνικά](translations/README.el.md) | [Türkçe](translations/README.tr.md) | [עברית](translations/README.he.md) | [Deutsch](translations/README.de.md) | [Română](translations/README.ro.md)

# About

Tool for automatic executables porting to Linux and Windows.

The relinker-only build runs on macOS, including Apple silicon.

[**Web converter**](https://boykopovar.github.io/AnyPS5/) - files stay on your device.

Includes a [relinker](../../core/relinker) that converts executable to the target system's native format and implementations of [system prx libraries](../../core/libs/prx) suitable for dynamic linking. No emulation or separate runtime process.

[**Discord**](https://discord.gg/x9naWVzC6A), [Usage](../user/USAGE.md), [Build instructions](../dev/BUILD.md), [Architecture](../dev/ARCHITECTURE.md), [Technical debt of the project](../dev/TechnicalDebt.md), [code style conventions](../dev/CONVENTIONS.md), [contributing](../../CONTRIBUTING.md)

## Status

[![libraries](https://boykopovar.github.io/AnyPS5/badge-libraries.svg)](https://boykopovar.github.io/AnyPS5/progress.html) [![RDNA2 reference shader forms decoded](https://boykopovar.github.io/AnyPS5/badge-shaders.svg)](https://boykopovar.github.io/AnyPS5/progress.html) [![gfx1013 reference shader forms decoded](https://boykopovar.github.io/AnyPS5/badge-shaders-gfx1013.svg)](https://boykopovar.github.io/AnyPS5/progress.html) [![implemented in 7 days](https://boykopovar.github.io/AnyPS5/badge-week.svg)](https://boykopovar.github.io/AnyPS5/history.html)

[![progress map](https://boykopovar.github.io/AnyPS5/progress.svg)](https://boykopovar.github.io/AnyPS5/progress.html)

[Progress history](https://boykopovar.github.io/AnyPS5/history.html)

<sub>* System libraries: percentage of the functions known to the project so far (declared in [core/libs/prx](../../core/libs/prx)), not of every PS5 system function. The total grows as more functions are declared.</sub>

Unsupported or unexpected states throw a C++ exception, usually `std::runtime_error`. An exception that nothing catches prints its `what()` to stderr and ends the process.

The [shader recompiler](../../core/shader/recompiler/Recompiler.cpp) successfully produces SPIR-V (validated via [Spirv-Tools](../../3rdparty/SPIRV-Tools) when built with `ANYPS5_ENABLE_SPIRV_TOOLS`).

## Compatibility

Per-game status and test reports live in the [Game bring-up](https://github.com/boykopovar/AnyPS5/discussions/categories/game-bring-up) discussions, one thread per title.

## Input mapping

SDL-mapped game controllers are supported, including analog sticks and triggers. Keyboard and mouse controls can be configured with an `anyps5-input.ini` file. See [input mapping](../user/INPUT_MAPPING.md) for the supported devices and configuration format.

## Disclaimer

This project is intended for interoperability, research, preservation, and compatibility purposes. It does not include, distribute, or require copyrighted software, firmware, cryptographic keys, or proprietary libraries. Users are responsible for ensuring that any binaries used with this project are obtained and used in accordance with applicable laws and their respective license terms.

AnyPS5 is an independent project and is not affiliated with, authorized or endorsed by Sony Interactive Entertainment. "PlayStation" and "PS5" are trademarks of Sony Interactive Entertainment Inc.

## License

This project is licensed under the GNU General Public License version 2 only.
