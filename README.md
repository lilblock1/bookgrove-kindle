# BookGrove Kindle

**BookGrove** is an independent, customizable reader and library UI for the jailbroken 2024 Kindle Basic (11th gen, KT6) running Kindle firmware 5.17.1.0.4.

## Project direction

- A home/library inspired by the approved BookGrove v9 prototype.
- Library modes: Covers, List, and Spines.
- A selected-book preview with reading progress and a book-options menu.
- A reader engine owned by this project, with per-book progress, bookmarks, and configurable typography.
- Wi-Fi/Bluetooth kept available through the existing Kindle OS services where possible.
- Stock Kindle OS and its recovery route preserved.

## Current status

**Early native scaffold — not an installable release yet.**

The native C scaffold includes a framebuffer UI layer using FBInk for low-level drawing, basic library scanning, an initial TXT/Markdown reader, touch input, and saved settings. EPUB/PDF rendering, embedded cover extraction, full metadata indexing, and the Kindle-compatible cross-build still need implementation and device testing.

Do not install this source as a firmware update. It does not replace the Kindle OS, and it has not yet been validated on the physical KT6.

## Safety rules

- Do not overwrite Kindle firmware, kernel, recovery, or system partitions.
- Do not stop or disable Kindle services as part of early testing.
- Launch manually while testing; do not install automatic startup until display, touch, sleep/wake, exit, and recovery have been verified.
- Keep settings and caches under the app's own `/mnt/us/bookgrove/` directory.
- Validate all build outputs against the device's actual ABI and system libraries before running them.

## Build and checks

See [docs/building.md](docs/building.md) for native build prerequisites. A host-only syntax check is available:

```sh
make check
```

A device binary requires a compiler/sysroot compatible with the Kindle firmware and an FBInk library built for the same target. Host compilation alone does not prove the binary will run on the Kindle.

## Roadmap

See [docs/milestones.md](docs/milestones.md) and [docs/reader-engine-design.md](docs/reader-engine-design.md).

## Third-party component

[FBInk](https://github.com/NiLuJe/FBInk) is used solely for low-level E Ink framebuffer drawing and refresh. It is a separate GPL-3.0-or-later dependency.

## Target device

- Kindle Basic, 2024 (11th generation / KT6)
- Kindle firmware 5.17.1.0.4
- Jailbroken
- Development host: macOS

Other Kindle models/firmware are not claimed to be supported yet.
