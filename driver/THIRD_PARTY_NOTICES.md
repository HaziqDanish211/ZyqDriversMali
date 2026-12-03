# Third-party notices

The build source is Mesa 26.3.0-devel at commit
[`5a07217f034b3e50d8c7c7794f97a2df1742613b`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/5a07217f034b3e50d8c7c7794f97a2df1742613b).
The universal kbase patch profile is from
[zenithblue-oss/panvk-kbase-android `panvk-kbase-v0.1.0-rc4`](https://github.com/zenithblue-oss/panvk-kbase-android/tree/panvk-kbase-v0.1.0-rc4),
commit `5b87b74d3e2580d5816e7f2c629f6f016a462f28`. The original source
lineage includes [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk).

The release build applies the upstream `g615-v11-csf` universal profile. The
additional 49 downstream patches described for this project were not supplied
as source patches and are not included.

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

The `.adpkg.zip` contains `meta.json`, `libvulkan_panfrost.so`, and
`LICENSES.txt`; the archive keeps applicable notice and license texts outside
the metadata so driver importers with metadata-size limits can read the
package. This repository also retains Mesa's `licenses/` texts, the project's
`LICENSES/` texts, and this notice. The root README lists other community
repositories reviewed as research references; their source and binaries are
not included unless explicitly identified above or in the relevant
source-file notices.
