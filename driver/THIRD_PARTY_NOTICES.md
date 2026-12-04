# Third-party notices

The provisional build fetches official
[Mesa](https://gitlab.freedesktop.org/mesa/mesa) commit
`feeadb5f55f4ba14a5c5ddc84ba20177e419cffb` (`26.3.0-devel`) and applies the
8-entry core series in `patches/fourfectvk-test9/series`. The 14 experimental
patches and dependent ZyqDiagnostics patch are listed separately in
`patches/fourfectvk-test9/series-candidates` and excluded from the default
build. Patch purpose, ordering, application evidence, and SHA-256 digests are
recorded in `patches/fourfectvk-test9/manifest.txt`. The upstream patch files are
from [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm), public Test9
source commit `7f28e47db6e50215fbe2935cecaf048f23d6dbfb`. The upstream project
reports Test9 CTS and device results; those results do not validate this
repository's migrated source, NDK build or package.

The provisional core series also includes a ZyqDriversMali-local NIR lowering change
for Panfrost CLC helper shaders. It is not part of the Noysz source commit.

The G57 JM core-requirement fix in
[mexicanbr0auth/mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57),
commit `669c3a0d24a4e6266b80f853356f4ed79a5e329c`, is already represented in
the selected stack's `0x16` JM VTC requirement. No additional code from that
repository was merged; its status notes still report black WSI output from a
failed sampled texture read.

[FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source)
targets kbase CSF GPUs such as Mali-G710 and G925, not the requested G57 JM
profile, so its implementation was not merged.

This build targets G57 v9 JM only. It does not claim support for other GPU
families, and the migrated source has not been built or tested on this
repository's target device.

Mesa files and Mesa-derived patches retain their per-file license and copyright
notices; this project does not relicense upstream code. Consult `docs/license.rst`,
the SPDX headers, and the pinned Mesa checkout's `licenses/` directory.
Project-specific build, packaging and documentation changes are MIT licensed
(`LICENSE`).

The following non-MIT licenses are relevant to the Android build:

- Arm Mali kbase UAPI headers, including `src/panfrost/lib/kmod/kbase_uapi.h`:
  GPL-2.0 WITH Linux-syscall-note. This userspace interface header retains its
  upstream SPDX notice.
- Android platform stub headers under `include/android_stub/`: Apache-2.0,
  copyright the Android Open Source Project.
- libdrm and Expat: MIT. zlib: Zlib license. These are fetched by Meson at
  configure time; the build links libdrm and zlib into the driver.

Generated G57 `.adpkg.zip` packages contain `meta.json`,
`libvulkan_panfrost.so`, and `LICENSES.txt`. Packages are experimental and
must not be treated as system-driver replacements. The packaging script
includes license texts from the pinned Mesa source checkout and this project.
