# Third-Party Notices

inhear includes or may distribute the third-party components listed below. These components remain subject to their respective licences. The MIT licence in the project root applies only to original inhear code, not to third-party components.

## Qt 6.12.1

- Components: Qt Core, Gui, Network, Sql, Svg and Widgets.
- Distributed plugins include Qt platform, image-format, SQL, TLS, SVG, style, touch and network-information plugins.
- Copyright: The Qt Company Ltd. and other contributors.
- Licence: Qt Open Source licensing terms. The relevant Qt components offer LGPLv3 and/or GPL licensing alternatives as indicated by the Qt 6.12.1 SBOM.
- Licence text: `licenses/qt/LICENSE`
- Official project: https://www.qt.io/

The Qt libraries are dynamically linked. The corresponding Qt source code and applicable notices must be made available to users. See the release documentation for source and relinking instructions.

## libpff

- Project: https://github.com/libyal/libpff
- Licence: LGPL-3.0-or-later, subject to verification against the distributed version and applicable source files.
- Licence texts: `licenses/libpff/COPYING` and `licenses/libpff/COPYING.LESSER`
- Distributed library: `libpff.dll`

## zlib

- Copyright: Jean-loup Gailly and Mark Adler.
- Licence: zlib licence.
- Licence text: `licenses/zlib/LICENSE`
- Distributed library: `zlib.dll`

## Qt bundled third-party components

The Qt 6.12.1 SBOM identifies third-party components and licence conclusions including:

| Component | SBOM licence conclusion |
|---|---|
| PCRE2 | BSD-3-Clause with PCRE2 binary-like packages exception |
| zlib | zlib |
| libpng | Libpng AND libpng-2.0 |
| libjpeg | IJG AND BSD-3-Clause |
| FreeType | FTL OR GPL-2.0-only |
| HarfBuzz | MIT |
| double-conversion | BSD-3-Clause |
| libpsl | BSD-3-Clause |
| Unicode data and CLDR | Unicode-3.0 |
| tlexpected | CC0-1.0 |
| md4c | MIT |
| Vulkan Memory Allocator | MIT |
| SQLite | blessing |

These are SBOM-recorded conclusions. Applicability to the distributed binaries and the corresponding upstream notices must be confirmed against the exact Qt source/build configuration before release.

## Microsoft Visual C++ Runtime

The Windows distribution may include the Microsoft Visual C++ Redistributable. Its redistribution is subject to Microsoft's applicable terms.

## Other bundled runtime components

The portable distribution also contains graphics/compiler runtime files such as `opengl32sw.dll`, `d3dcompiler_47.dll`, `dxcompiler.dll` and `dxil.dll`. Their origin, applicable terms and redistribution permissions must be confirmed for the release.

## Disclaimer

Third-party names and licences are acknowledged here for attribution and compliance purposes. This document is a working inventory, not a legal opinion or a substitute for reviewing the applicable licence terms and source distributions.
