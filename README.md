# pkgj

[![Downloads][img_downloads]][pkgj_downloads] [![Release][img_latest]][pkgj_latest] [![License][img_license]][pkgj_license]

This homebrew allows to download & unpack pkg file directly on Vita together with your [NoNpDrm][] or [NoPsmDrm][] fake license.
for PSP can be played using [Adrenaline][] or directly from livearea using [NoPspEmuDrm][] 

This repository is an active fork of [blastrock/pkgj](https://github.com/blastrock/pkgj) maintained at [0xONI-R/pkgj](https://github.com/0xONI-R/pkgj). Release builds and the in-app update check point to this fork's GitHub releases; see [CHANGELOG.md](CHANGELOG.md) for the changes since upstream 0.59-beta2.

# Features

* **works on** all PS Vita models, including PSTV.
* **easy** way to see list of available downloads, including searching, filter & sorting.
* **standalone**, no PC required, everything happens directly on Vita.
* **automatic** download and unpack, just choose an item, and it will be installed, including bubble in live area.
* **background downloads**, now supports native bgdl function, so you can do whatever you want on the console while content is downloading.
* **queues** multiple downloads, including a PKGj wait queue (`bgdl_queue.txt`) that feeds LiveArea as soon as its previous download finishes.
* **multi-select batch install**: mark games/demos/themes with SELECT and press OK to queue them all into LiveArea (START clears the selection).
* **personal annotations**: per-title flag and comment stored locally in `annotations.db`.
* **auto-update check** against the `0xONI-R/pkgj` GitHub releases (pre-releases included, semantic version comparison).
* **supports** the TSV file format.
* **installs** Game Updates, DLCs, Demos, Themes, PSM, PSP games, PSP DLCs, and PSX games.

# Download

Get latest version as [vpk file here][pkgj_latest]. Release assets are named `PKGj-<version>.vpk` (plus `pkgj_cli-<version>`, `pkgj_sim-<version>` and SHA-256 checksums). Release workflow builds use title ID `PKGJ00099` and app name `PKGj`, so they can be installed alongside a stock `PKGJ00000` build.

# Usage

Make sure unsafe mode is enabled in Henkaku settings.

Developed and tested on PS Vita firmware 3.74 with HENkaku/Enso (NoNpDrm for licensed content). Firmware 3.65 or lower requires iTLS-Enso for HTTPS (see Q&A).

Using application is pretty straight forward. Select item you want to install and press X and follow the instructions. To sort/filter/search press triangle.
It will open context menu. Press triangle again to confirm choice(s) you make in menu. Or press O to cancel any changes you did.

Press left or right button to move page up or down.

# Configuration

pkgj is shipped with valid default URLs. If you wish to change some settings, they can be configured through `ux0:pkgj/config.txt` or `ur0:pkgj/config.txt`.

PKGj resolves its configuration folder at startup (`pkgi_get_config_folder()`): the first of `ur0:pkgj`, `ux0:pkgj`, `ur0:pkgi`, `ux0:pkgi` that already contains `config.txt`; if none exists, `ux0:pkgj` is created and used. The chosen folder holds `config.txt`, `annotations.db`, `bgdl_queue.txt`, `log.txt` and temporary download files. The cover cache defaults to `ux0:pkgj/cover` unless `thumbnail_folder` is set in `config.txt`.

| Option | Description |
| --- | --- |
| `url_games <URL>` | The URL of the PS Vita game list |
| `url_psv_demos <URL>` | The URL of the PS Vita demo list |
| `url_dlcs <URL>` | The URL of the PS Vita DLC list |
| `url_psv_themes <URL>` | The URL of the PS Vita Theme list |
| `url_psm_games <URL>` | The URL of the PS Mobile list (see Q&A) |
| `url_psp_games <URL>` | The URL of the PSP game list |
| `url_psp_dlcs <URL>` | The URL of the PSP DLC list |
| `url_psx_games <URL>` | The URL of the PSX game list |
| `url_comppack <URL>` | The URL of the PS Vita compatibility pack list |
| `install_psp_as_pbp 1` | Install PSP games as EBOOT.EBP files instead of ISO files (see Q&A) |
| `install_psp_psx_location uma0:` | Install PSP and PSX games on `uma0:` |
| `no_version_check 1` | Do not check for update when starting PKGj |

# Q&A

1. Where to remove interrupted/failed downloads to free up the space(Only PSV Updates/PSX/PSP games)?

    In case of PSV content: Simply remove queued download in your livearea. If that doesn't work for any reason, you can always delete folder within `ux0:bgdl/t/` - each download will be in separate folder by the order in which they were queued.

    Installs that could not be sent to LiveArea yet are stored in `<config folder>/bgdl_queue.txt` and retried automatically while PKGj runs; delete a line from that file to cancel a parked install.

    For everything else: `ux0:pkgj` folder - each download will be in separate folder by its title id. Simply delete the folder & resume file.

2. Download speed is too slow!

    Typically you should see speeds ~1-2 MB/s. This is normal for Vita hardware. Of course it also depends on WiFi router you have and WiFi signal strength. But sometimes speed will drop down to only few hundred KB/s. This happens for pkg files that contains many small files or many folders. Creating a new file or a new folder takes extra time which slows down the download.
3. Cant background download for PSP games and dont appear on LiveArea
    
    To background download PSP Games, and to launch directly from livearea outside Adrenaline
    you will need the [NoPspEmuDrm][] plugin.
    
    also doing this will make them download as EBOOT files instead of ISO files.
4. I want to install PSP games as EBOOT file.

    Installing PSP games as EBOOT files is possible. It allows to install games faster and make them take less space. However, you will need to install the [npdrm_free][] plugin to make them work.

    To install PSP games as EBOOT files, just add the following line to your config:
    ```
    install_psp_as_pbp 1
    ```

    If you want to switch back to the other mode, simply remove the line. Writing 0 is not sufficient.

5. I can't play PSP games, it says "The game could not be started (80010087)".

    You need to install the [npdrm_free][] plugin in VSH, or install games as ISO.

6. The PSM Games don't work.

    If you followed the instructions for [NoPsmDrm][], you can try to activate your account for psm games using [NoPsmDrm Fixer](https://github.com/Yoti/psv_npdrmfix).

7. Can't download Updates or DLCs on my PSTV

    This error is caused by AntiBlackList. To fix it, completely undo then uninstall AntiBlackList and install [DolcePolce](https://silica.codes/Li/dolcepolce) plugin instead.

8. How do I use compatibility packs?

    Compatiblity packs are deprecated and disabled by default. It is recommended to use [reF00D](https://github.com/dots-tb/reF00D) or [0syscall6](https://github.com/SKGleba/0syscall6). If you would still like to use compatiblity packs, set `url_comppack` to `https://gitlab.com/nopaystation_repos/nps_compati_packs/raw/master/` in the config file. Firmwares 3.65 or lower require iTLS-Enso for TLS. The compatibility pack list has not been updated since Oct 2019.

# Building

pkgj uses Conan 2 and CMake to build. The recommended way is `ci/ci.sh`, which sets up a Poetry virtualenv with Conan, copies the Vita Conan profile, exports the local recipes (`conan-vitasdk`, `conan-fmt`, `conan-libzip`, `conan-vitasqlite`) and builds both `pkgj_cli` for the host and `pkgj.vpk` for the Vita.

Prerequisites:

*  Debian packages (or their equivalents):

  - build-essential
  - git-core
  - make
  - cmake
  - ninja-build
  - python3, python3-pip
  - Poetry (`pip install 'poetry<2.0'` or `python3-poetry`), the project's Python dependency manager
  - for the host simulator: `libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev libcurl4-openssl-dev pkg-config`

No manual VitaSDK installation is needed: `ci/conan-vitasdk` downloads the pinned VitaSDK 2026.08 autobuild (`sdk-core-2026.08.0`) plus checksum-pinned add-on libraries through Conan on the first build. `ci/pyproject.toml` requires Conan `^2.0.7` (the lockfile pins 2.0.7; the recipe was also verified with Conan 2.0.17).

Convenience wrapper: `./build.sh host` builds `pkgj_cli` and `pkgj_sim` in `ci/buildhost/`; `./build.sh vita` builds `ci/build/pkgj.vpk`; `./build.sh vita-test` builds a test VPK with title ID `PKGJ00099` in `ci/buildtest/`.

pkgj will be built in `ci/build` and `ci/buildhost`; you can rebuild anytime by running ninja in the same directory.

You can set environment variable `PSVITAIP` (before running cmake) to IP address of
Vita, that will allow to use `make send` for sending eboot.bin file directly to the app folder (`ux0:app/PKGJ00000` by default, `ux0:app/PKGJ00099` for the test build).

To enable debugging logging pass `-DPKGI_ENABLE_LOGGING=ON` argument to cmake. Then application will send debug messages to
UDP multicast address 239.255.0.100:30000. To receive them you can use [socat][] on your PC:

    $ socat udp4-recv:30000,ip-add-membership=239.255.0.100:0.0.0.0 -

Host-side queue smoke test (no Vita needed):

    $ tests/run_smoke.sh

See [docs/queue-smoke.md](docs/queue-smoke.md) for the host test and the on-device checklist.

# Publishing a release (for maintainers)

Pushing a tag in the form `v0.61` (or a pre-release such as `v0.61-test1`) triggers
`.github/workflows/release.yml`. It builds the Vita VPK (`PKGJ00099`, app name
`PKGj`, display/param version taken from the tag) and the host binaries, names
them `PKGj-<version>.vpk`, `pkgj_cli-<version>` and `pkgj_sim-<version>`, writes
SHA-256 checksums, and publishes a GitHub Release. Tags containing `test`, `beta`,
`alpha` or `rc` are marked as pre-releases. Branch pushes only run the build CI
(`.github/workflows/build.yml`); tags are the single release path.

# License

This software is released under the 2-clause BSD license.

puff.h and puff.c files are under [zlib][] license.

[NoNpDrm]: https://github.com/TheOfficialFloW/NoNpDrm/releases
[npdrm_free]: https://github.com/kyleatlast/npdrm_free/releases
[NoPsmDrm]: https://github.com/frangarcj/NoPsmDrm/
[NoPspEmuDrm]: https://github.com/LiEnby/NoPspEmuDrm
[Adrenaline]: https://github.com/TheOfficialFloW/Adrenaline
[zrif_online_converter]: https://rawgit.com/mmozeiko/pkg2zip/online/zrif.html
[pkg_dec]: https://github.com/weaknespase/PkgDecrypt
[pkg_releases]: https://github.com/0xONI-R/pkgj/releases
[vitasdk]: https://vitasdk.org/
[libvita2d]: https://github.com/xerpi/libvita2d
[PSDLE]: https://repod.github.io/psdle/
[socat]: http://www.dest-unreach.org/socat/
[zlib]: https://www.zlib.net/zlib_license.html
[pkgj_downloads]: https://github.com/0xONI-R/pkgj/releases
[pkgj_latest]: https://github.com/0xONI-R/pkgj/releases
[pkgj_license]: https://github.com/0xONI-R/pkgj/blob/master/LICENSE
[img_downloads]: https://img.shields.io/github/downloads/0xONI-R/pkgj/total.svg?maxAge=3600
[img_latest]: https://img.shields.io/github/release/0xONI-R/pkgj.svg?maxAge=3600
[img_license]: https://img.shields.io/github/license/0xONI-R/pkgj.svg?maxAge=2592000

:)