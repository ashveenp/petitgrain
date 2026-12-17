# Licensing

Petitgrain is **GPL-3.0-only** (`LICENSE`, and `licence = "GPL-3.0-only"` in `app/fm1.toml`).

## Third-party code

| Part | Licence | Where |
| --- | --- | --- |
| fm1-base (platform layer, simulator, emulator, tools) | MPL-2.0, file by file | `base/` (git submodule, pinned) |
| felucca-bsp (chip and board support) | see its own files | `base/bsp/` (nested submodule) |
| Barlow fonts | SIL OFL 1.1 | fetched by the build from `base/web/fonts` |
| JieLi AC79 SDK files used by the build | Apache-2.0 | downloaded at build time, never committed |

`app/` started as a copy of `base/template/` (MPL-2.0, Charles Vestal), with Pirogue's small adaptations (name, no Bluetooth).
Those files keep their own headers.

## Ported code

Every ported file keeps its copyright header and is listed here.

| Petitgrain file | Ported from | Copyright holder(s) | Notes |
| --- | --- | --- | --- |
| (none yet) | | | |

`reference/` was written for this project and contains no third-party code.

## Music

The sound GLASS was designed after Glide, a DX7 patch by Brian Eno printed in Keyboard magazine in 1987. The patch files are not in this
repository, and must not be added.

`docs/NEROLI.md` holds measurements of a recording. No audio and no melody from it is in this repository, and none may be added.
