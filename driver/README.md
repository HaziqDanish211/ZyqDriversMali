# ZyqDriversMali PanVK Android build for Mali-G57

This is a provisional experimental Android kbase build targeting Mali-G57
(Valhall v9, job manager). It uses pinned upstream Mesa and a provisional core
patch series. The clean Android arm64 build and G57 0.1.0 package completed;
physical-device validation is pending.

The selected Mesa base is `feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`
(`26.3.0-devel`). The patch stack is pinned to Noysz
`panvk-g99-jm` Test9 source commit
`7f28e47db6e50215fbe2935cecaf048f23d6dbfb` and is listed in
[`patches/fourfectvk-test9/series`](patches/fourfectvk-test9/series).
Test9 is the upstream snapshot's name; it was not a previous build in this
repository.

`build.sh` applies only the 8 entries in `series`. The 14 experimental
`patches-candidates/` patches and the dependent ZyqDiagnostics patch are
separately ordered in `series-candidates` and excluded from the default build.
The old 23-entry order was not valid from a clean checkout: the ZyqDiagnostics
patch depended on `initial_commit` added later by the memory candidate. The
new candidate order fixes source applicability. The candidate stack has not
been compiled or device-tested. The 8-patch provisional core compiled and
packaged successfully; physical-device validation remains pending. See
[`manifest.txt`](patches/fourfectvk-test9/manifest.txt) for patch hashes,
intent, dependencies, and application evidence.

## Building

The build requires Linux or WSL, network access, and:

| Tool | Version / notes |
|---|---|
| Android NDK | r27d (`27.3.13750724`), API 29 arm64 compiler |
| Meson | 1.4.0 or newer |
| Ninja | Recent version |
| Python 3 | With `mako`, `packaging`, and `pyyaml` |
| `glslangValidator` | 12.2 or newer |
| LLVM, clang, libclc, SPIR-V LLVM translator | Matching major versions; LLVM 18.1.3 was used for the previous source, not validated against this migration |

On Ubuntu, install the host dependencies and a recent Meson. Ubuntu 24.04's
repository Meson may be older than the required 1.4.0, so install Meson with
pipx:

```sh
sudo apt install pipx ninja-build glslang-tools pkg-config python3-mako \
    python3-packaging python3-yaml llvm-18-dev libclang-18-dev clang-18 \
    libclc-18-dev libllvmspirvlib-18-dev
pipx install 'meson>=1.4'
```

Then run:

```sh
./build.sh /path/to/android-ndk-r27d
```

The NDK path may instead be set in `ANDROID_NDK_HOME` or `ANDROID_NDK_ROOT`.
The script fetches the pinned official Mesa commit, applies the provisional
core patch series and Android logging support, then builds
`libvulkan_panfrost.so`. Host and Android build files and the source checkout
are cached in `build-zyq-g57-alpha-0.1.0/` by default; `BUILD_DIR` changes that
location. `MESA_DIR` may point to a clean checkout of the exact pinned Mesa
commit or one previously prepared and verified by this script. It rejects
other origins, revisions, and unrecognized local source changes.
The build script verifies the upstream origin and revision before building.
It writes `source-manifest.txt` with the patched Git tree ID, patch digests,
NDK/API, build profile, and compiler/tool versions. The package metadata also
records the patched Git tree ID. Meson dependency archives are cached under
`$XDG_CACHE_HOME/meson-packagecache` (or `$HOME/.cache/meson-packagecache`).
The local patch lowers small indirect function-temporary array accesses before
generic explicit-I/O lowering; this avoids malformed 32-bit generic addresses
in the Panfrost helper tessellation shader. It also routes Bifrost
`read_invocation` through the existing limited-CLPER fallback so the older
architecture helper kernels can be generated, and guards optional Panthor
fallbacks when this kbase-only build omits the Panthor backend.

The shared library is written under
`$BUILD_DIR/build-android/src/panfrost/vulkan/libvulkan_panfrost.so`.
The branded `zyqdriversmali-g57-0.1.0-*.adpkg.zip` package is written
to `dist/`. The verified build used four workers and produced
`dist/zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip`. Use it only with
a custom driver loader; it is not a system-driver replacement. Android
emulators may not provide Mali-G57 hardware or the kbase interface. Driver
loading, game launch, rendering and stability remain untested.

## Build and ELF audit

The newly generated G57 0.1.0 package contains a stripped ELF64 little-endian
AArch64 library with SONAME `libvulkan_panfrost.so`. It exports
`vk_icdGetInstanceProcAddr`, `vk_icdGetPhysicalDeviceProcAddr` and
`vk_icdNegotiateLoaderICDInterfaceVersion`. Its metadata records Mesa commit
`feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`, patched source tree
`33a42a6dd8e3421826ff053f5b33ca4dde68f6bb`, and build-input digest
`sha256:53f269379fd75e86d9567328715c91cacfe8613cd562a5243e62e37be8a9ce03`.
The build manifest also records NDK r27d, API 29, arm64-v8a, and compiler and
tool versions. The library's `DT_NEEDED` entries are
`libhardware.so`, `libnativewindow.so`, `libm.so`, `libdl.so` and `libc.so`;
no Qualcomm or Adreno-specific dynamic dependency was found.

The ELF has RUNPATH `$ORIGIN/../../android_stub`, but the package does not
include that directory. The system libraries may satisfy its Android
dependencies, but resolution inside a custom loader namespace has not been
verified. A device-side loader test is still required.

Compilation and ELF structure are verified; loader behavior, rendering and
stability on hardware are not.

The source patch stack's upstream project reports its own Test9 validation.
That is reference evidence only; it is not evidence that this NDK cross-build
or a package produced here is equivalent.

## ZyqDiagnostics memory-tracker candidate

The extended memory-tracker patch is excluded from the provisional core build.
The following describes the candidate implementation, not a feature claim for
the current package. It intends to use
`/storage/emulated/0/ZyqDriversLog/`, with `crashes/`, `memory/`, `display/`,
and `system/` categories. Crash and display report generation is not
implemented yet.

In the candidate patch, the PanVK memory tracker starts automatically. Set
`PANVK_MEM_PROF=0` to disable it; a value containing `/` selects a custom
output file. On non-Android builds, set `PANVK_MEM_PROF=1` to enable it.

The driver first tries
`/storage/emulated/0/ZyqDriversLog/memory/panvk_memtrack_<package>_<time>_<pid>.txt`.
Because Android scoped storage can deny native writes to shared storage,
it then falls back to
`Android/data/<package>/files/ZyqDriversLog/memory/`, and finally the app's
private cache directory. Mesa logs the selected report path to Android logcat
using the `MESA` tag; the system log path is announced there too. If no file
location is writable, the failure is reported to logcat and the tracker uses
stderr.

Samples are taken at most once every two seconds while PanVK queue submissions
are active, plus a final sample on orderly device teardown. The report
distinguishes process-wide kbase GPU virtual-address allocations from known
initial backing, lists dma-buf imports whose backing amount is not measured,
and includes cumulative allocation/free counts, failed allocations, and
process-lifetime peak GPU VA. `VkDeviceMemory` is listed separately; Android
process RAM is not presented as GPU memory.

This is not a background timer or a crash handler. Idle periods may not be
sampled, and `SIGKILL`, force-stop, or reboot cannot be relied on to flush a
report. Ring-buffer history, crash reports, and next-launch session recovery
are not implemented. Eden and the Driver Manager are not integrated with this
feature.

Mesa diagnostics try
`/storage/emulated/0/ZyqDriversLog/system/mesa_log_<app>_<time>.txt`, with the same
app-specific external-storage and private-cache fallbacks, and are also sent
to Android logcat.

## Licensing

Project-specific changes are MIT licensed in [`LICENSE`](LICENSE). Mesa and
Mesa-derived files retain their per-file notices. Android stub headers are
Apache-2.0; the kbase userspace interface retains its
GPL-2.0-with-Linux-syscall-note notice. See
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md), Mesa's `licenses/`, and
`LICENSES/`.

This project is not affiliated with or endorsed by Arm, MediaTek, Google, or
the Mesa project.
