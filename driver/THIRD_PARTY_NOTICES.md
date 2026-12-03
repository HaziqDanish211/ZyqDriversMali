# Third-party notices

The current driver source is Mesa 26.3.0-devel at commit
[`5a07217f034b3e50d8c7c7794f97a2df1742613b`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/5a07217f034b3e50d8c7c7794f97a2df1742613b).
It was prepared with the universal patch series from
[zenithblue-oss/panvk-kbase-android v26.3.1](https://github.com/zenithblue-oss/panvk-kbase-android/tree/panvk-kbase-v26.3.1),
commit `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc`. The original source lineage
includes [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk).
The strictly prepared universal source base is commit
`0c5a31c445f11edeb909ff4e617da96ec66a096a` (patch level `p0175`).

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

The package includes this notice, Mesa's `licenses/` texts, and the project's
`LICENSES/` texts. The root README lists other community repositories reviewed
as research references; their source and binaries are not included unless
explicitly identified above or in the relevant source-file notices.
