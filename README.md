# Unofficial patches for LibreOffice 26.8 on AIX

These patches make LibreOffice 26.8 run on AIX 7.3 (POWER, 64 bit) with a GTK3 user interface. The repository holds patches, build scripts and a small test. It has no binaries.

This is part of a personal project to port modern software to AIX, using AI. The full list is at [porting-to-aix-with-ai](https://github.com/okajimamas/porting-to-aix-with-ai).

![Calc on AIX](docs/calc-english-aix.png)

## Why this exists

I like AIX, and it made me sad that there is not a single supported web browser for it. So I decided to see modern software running on AIX, using AI.

This is an experimental project, not a polished or production-ready port, and it has only been tested lightly. If you use AIX, I hope it saves you some time.

## Credits

**The credit for this software belongs to the people who wrote it.** LibreOffice is the work of [its developers and contributors](https://www.libreoffice.org/credits/), the OpenOffice.org developers before them, and The Document Foundation (TDF), which backs the project. We are grateful for it. The source repository is [LibreOffice/core](https://github.com/LibreOffice/core).

This repository has only the differences that are needed to run it on AIX. These parts build on the work of others:

| Part | Whose work it is based on |
|---|---|
| UNO bridge `gcc3_aix_powerpc64` | The LibreOffice bridges for 64-bit POWER Linux and x86-64, with code from OpenOffice.org |
| AIX support in configure and sal | The AIX support in earlier releases of LibreOffice, such as 7.0, which showed what was needed. A few definitions are the same |
| Layout of C++ exceptions and type information in the bridge and in the test | The declarations in LibreOffice, which describe the libc++abi of the LLVM project, the libstdc++ of GCC and the Itanium C++ ABI |
| Changes to NSS and NSPR (in patch 0005) | NSS and NSPR, by Mozilla and their contributors, and the headers of [KaRaMeL](https://github.com/FStarLang/karamel) in NSS, by INRIA and Microsoft Corporation. LibreOffice 7.0 had a patch for AIX, `nss.aix.patch`, with some of the same changes |
| Changes to Poppler (in patch 0002) | [Poppler](https://poppler.freedesktop.org/), by the Poppler developers, based on Xpdf by Derek Noonburg and Glyph & Cog, LLC |

**Mistakes in the port are ours, not theirs.** Please report problems on AIX in this repository, not to LibreOffice or the other projects.

## How this was made

**Claude Code, the AI coding tool of Anthropic, wrote the code of this port**, including the patches, the scripts, the tests and this text. [okajimamas](https://github.com/okajimamas) directed the work. Claude Code built and tested it on real AIX 7.3 machines with POWER11 processors. What was tested, and what failed, is listed under [Test results](#test-results).

## Please note

- This is an unofficial port. TDF, IBM, Anthropic and the projects named above have not reviewed or endorsed it, and do not support it.
- It comes without any warranty. Keep copies of your documents.
- The patches have not been submitted to LibreOffice.
- LibreOffice is a trademark of The Document Foundation. AIX and POWER are trademarks of IBM. The names are used here only to say what the patches are for.

## What was tested

On AIX 7.3 TL4 SP2 with POWER11, over VNC and in Xvfb:

- **Works:** Calc, [Writer](docs/writer-english-aix.png), [Impress](docs/impress-english-aix.png), [Draw](docs/draw-english-aix.png) and [Math](docs/math-english-aix.png). We edited, saved and reopened files in the OpenDocument and Microsoft formats, and exported PDF. CJK text and input work ([picture](docs/calc-cjk-input-aix.png)).
- **Hardly works:** Base. It starts, but cannot create a database.

The automated tests and their failures are under [Test results](#test-results).

## Known problems

- Digital signatures work, but time stamps (RFC 3161) do not, because the build has no curl.
- These are left out of the build: PDFium, Java, Python macros, D-Bus, CUPS, OpenGL and the help files.
- mwm shows `?` in a window title for characters that the locale cannot convert, for example an en dash in the C locale.
- The libraries hold the path of the build directory. To run a copy from another place, set `LIBPATH`, as `build/localc` does.

## Test results

- UNO bridge: `BridgeTest` passes. Unit tests of sal, cppu, cppuhelper and salhelper: 1,671 of 1,673 pass. The other two are differences in AIX: `dlopen` returns a new handle for a library that is already open, and `expm1(-0.0)` returns `0.0`.
- Calc (sc): 174 test programs pass and 3 do not. Two are column widths that depend on the fonts. `sc_pdf_export` crashes, because PDFium is left out. This run was made on 28 December with all six patches.
- The build of 27 December, with all patches: `BridgeTest` and five test programs of Calc with 310 test cases pass.
- Pictures (15 test programs of vcl, after patch 0006): 3 test cases fail, 9 before the patch. The three expect values that do not fit this platform. We did not change the tests.
- Digital signatures: `xmlsecurity_signing` 36, `xmlsecurity_signing2` 3, `xmlsecurity_pdfsigning` 22 and `package2_test` 22 test cases pass.
- The tests of NSS itself (cipher, lowhash, cert, dbtests, tools, sdr, crmf, smime, merge and ec): 2,446 pass and 2 fail, because `crmftest` is not built.

## The patches

They apply in this order to commit `73d6d445e5f05a7d3b8ae04fe6bf249b5b612d12` of the branch `libreoffice-26-8` of [LibreOffice/core](https://github.com/LibreOffice/core).

| Patch | Contents |
|---|---|
| `0001-aix-port.patch` | configure, gbuild, sal, the memory layout of UNO types, and the new UNO bridge `gcc3_aix_powerpc64` |
| `0002-build-fixes.patch` | What the first complete build needed, in LibreOffice and in the bundled libraries |
| `0003-gtk3-and-tests.patch` | GTK3 build, and tests for features that are left out |
| `0004-locale-and-byte-order.patch` | Text encoding from the locale. Byte order of pivot formulas in xlsb files and of binary dBase fields |
| `0005-nss-and-window-title.patch` | NSS, for passwords and signatures. Window titles for mwm |
| `0006-pictures-and-popups.patch` | Pictures on big-endian machines. Popup placement and accessibility ids in GTK3 |

Parts of 0004 and 0006 fix the byte order of big-endian machines in general, not only AIX.

## Building

This is a guide for people who know AIX and have built large software before. On 27 December 2026 we followed these steps in an empty directory. The GTK3 version built without errors in about 50 minutes, with 48 parallel jobs on a machine with 48 POWER11 cores. The headless version, with all six patches, built without errors on 28 December in about 34 minutes on the same machine. It converted xlsx to CSV, and xlsx, odt and odp to PDF.

GTK3 and libc++ for AIX are needed first. This repository does not explain how to build them, and our test used the copies we already had.

### What you need

- AIX 7.3, a user other than root (the LibreOffice makefiles refuse root), and room for the build. We gave it a file system of 200 GB.
- The AIX filesets `bos.adt.*` and `X11.adt.*`.
- LLVM 22.1.8 for AIX from the LLVM project, and libc++, libc++abi and libunwind 22 as shared libraries (`-DCMAKE_AIX_SHARED_LIBRARY_ARCHIVE=ON`).
- From the AIX Toolbox, in `/opt/freeware`: bash, GNU make 4.4, autoconf 2.72, automake, m4, libtool, bison, flex, gperf, perl, python3 3.12, meson, ninja, pkg-config, GNU tar, patch and sed, zip, unzip, xz, git, and curl or wget. For GTK3 also the development packages of fontconfig, freetype2, glib2, gdk-pixbuf, gettext and libxml2. Some of them may not be needed.
- `xsltproc`. We built it from libxslt 1.1.45.
- GTK 3.24.43 with cairo, pango, ATK, libepoxy and the X11 libraries (`DEPS_DIR`). For the headless version this is not needed.

### Steps

Set the four paths at the top of `build/env.sh`, or export the variables before. `LO_ROOT` is the work directory, and `REPO` below is this repository.

    . REPO/build/env.sh
    mkdir -p $LO_ROOT/dl $LO_ROOT/tmp $LO_ROOT/obj $LO_ROOT/tools/bin
    cp REPO/build/lo-clang REPO/build/lo-clang++ $LO_ROOT/tools/bin     # and xsltproc

    git init $LO_ROOT/core && cd $LO_ROOT/core
    git fetch --depth 1 https://github.com/LibreOffice/core 73d6d445e5f05a7d3b8ae04fe6bf249b5b612d12
    git checkout FETCH_HEAD
    for p in REPO/patches/*.patch; do git apply --index $p || break; done     # whitespace warnings are harmless

The interface is in English. For more languages, get the translations and add an option such as `--with-lang="en-US de ja"` to `configure-gtk3.sh` below.

    git init $LO_ROOT/core/translations && cd $LO_ROOT/core/translations
    git fetch --depth 1 https://github.com/LibreOffice/translations e27d479ec93eeab2d70a2931c6804c8b340795ac
    git checkout FETCH_HEAD

Then build:

    cd $LO_ROOT/obj
    NOCONFIGURE=1 ../core/autogen.sh
    JOBS=32 REPO/build/configure-gtk3.sh
    gmake build

The build downloads the bundled libraries from LibreOffice to `$LO_ROOT/dl`. For a version without a user interface, which can convert files, make the directory `$LO_ROOT/obj-headless`, and use it with `build/configure-headless.sh` in the same way. This version comes without text fonts, and without them the text in a PDF is mostly boxes. Copy fonts, for example Liberation Sans, to `$LO_ROOT/obj-headless/instdir/share/fonts/truetype`.

### Running

`build/make-gtk3rt.sh ICONS FONTS [PIXMAN]` collects the libraries, icons and fonts in `$LO_ROOT/gtk3rt`. Then start LibreOffice with `build/localc`:

    build/localc file.xlsx
    build/localc --writer      # also --impress, --draw, --math

`ICONS` is a directory with the icon themes Adwaita and hicolor as PNG files. `FONTS` is a directory with fonts for the scripts you use besides Latin, for example Noto Sans CJK. The language of the interface follows `LANG`. `LANGUAGE=en` selects English.

**Use pixman 0.46.4 or later.** The pixman 0.42.2 that we had in `/opt/freeware` reverses the bytes of pixels when it makes a picture smaller, so the colours are wrong. In our test 80 of 280 cases were wrong with 0.42.2 and none with 0.46.4. We built it with gcc:

    meson setup _b --libdir=lib --buildtype=release --wrap-mode=nodownload -Ddefault_library=shared -Dgtk=disabled -Dlibpng=disabled -Dopenmp=disabled -Dtests=disabled -Ddemos=disabled
    ninja -C _b && meson install -C _b

With the old one, `PIXMAN_DISABLE=fast` avoids the error, but scaling is two to three times slower.

## C++ exception test

[tests/aix-eh-test](tests/aix-eh-test) checks what the UNO bridge needs from the compiler and the C++ library: exceptions, RTTI and `dlopen` across shared libraries. Run it before you try another compiler.

## License

- The new files for LibreOffice, the scripts, the tests and the documentation are under the Mozilla Public License 2.0. See [LICENSE](LICENSE). Copyright (c) 2026 okajimamas, for the parts that are new here.
- The UNO bridge, `solenv/gbuild/platform/aix.mk` (in 0001) and `tests/aix-eh-test/libb.cxx` are based in part on existing files of LibreOffice. They carry the notices of those files, which include the Apache License 2.0 ([text](LICENSES/Apache-2.0)). The NOTICE file that these notices refer to is [here](LICENSES/NOTICE-LibreOffice), as it is in LibreOffice.
- A change to an existing file is under the license of that file. For most files of LibreOffice this is the MPL 2.0. More than 40 of the changed files also have the notice of the Apache License 2.0 ([text](LICENSES/Apache-2.0)), for the parts that come from Apache OpenOffice. `solenv/bin/concat-deps.c` is under the GPL 3 ([text](LICENSES/GPL-3)).
- `external/nss/aix.patch.1` (in 0005) changes NSS and NSPR. Most of the changed files are under the MPL 2.0. These are not:
  - The four KaRaMeL headers, `builtin.h` and `lowstar_endianness.h` in `nss/lib/freebl/libcrux/karamel` and `nss/lib/freebl/verified/karamel`: "Copyright (c) INRIA and Microsoft Corporation. All rights reserved. Licensed under the Apache 2.0 and MIT Licenses." Texts: [Apache 2.0](LICENSES/Apache-2.0), [MIT](LICENSES/MIT) (the file of the KaRaMeL project).
  - `nspr/configure`, which Autoconf generated. It has the notice of the Free Software Foundation, which gives unlimited permission to copy, distribute and modify it.
- `external/poppler/aix.patch.1` (in 0002) changes Poppler, which is under the GPL 2 ([text](LICENSES/GPL-2)) or GPL 3.

The copyright of the original code stays with its authors.
