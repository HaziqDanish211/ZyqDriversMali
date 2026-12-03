# Third-party notices

The current build uses
[JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), pinned to
commit `fb3b49d016544c19d83e558462f2d29470e77c28`
(`26.3.0-devel`). The local G57 v9 job-manager port in
`patches/jimvulkan-g57-v9.patch` adapts Mesa-derived code informed by the
[ut-slayer Mesa G57 port report](https://github.com/ut-slayer/mesa-panvk-g57),
which is based on Mesa 26.3.0-rc3 and describes Linux `panfrost` testing.
Those Linux test results do not validate this Android kbase build.

The build does not use a universal kbase patch profile. It targets G57 v9 JM;
the Bifrost and CSF paths in the source are not claimed as newly validated.

Mesa files and Mesa-derived patches retain their per-file license and copyright
notices; this project does not relicense upstream code. Consult `docs/license.rst`,
the SPDX headers, and Mesa's `licenses/` directory. Project-specific build,
packaging and documentation changes are MIT licensed (`LICENSE`).

The following non-MIT licenses are relevant to the Android build:

- Arm Mali kbase UAPI headers, including `src/panfrost/lib/kmod/kbase_uapi.h`:
  GPL-2.0 WITH Linux-syscall-note. This userspace interface header retains its
  upstream SPDX notice.
- Android platform stub headers under `include/android_stub/`: Apache-2.0,
  copyright the Android Open Source Project.
- libdrm and Expat: MIT. zlib: Zlib license. These are fetched by Meson at
  configure time; the build links libdrm and zlib into the driver.

The current G57 `.adpkg.zip` contains `meta.json`,
`libvulkan_panfrost.so`, and `LICENSES.txt`. It is experimental and has not
been tested on a physical Mali-G57 Android device. This repository retains
Mesa's `licenses/` texts, the project's `LICENSES/` texts, and this notice.
Other community repositories are research references; their source and
binaries are not included unless explicitly identified above or in the
relevant source-file notices.
