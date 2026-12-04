# ZyqDriversMali PanVK Android build for Mali-G57

This is an experimental Android kbase build targeting Mali-G57 (Valhall v9,
job manager), based on pinned upstream Mesa. The 0.1.0 baseline built and
packaged successfully. The 0.1.1 Diagnostic build adds a kbase capability
reporting change and has passed clean Android arm64 build and static package
checks. The 0.1.2 Diagnostic build adds memory-map and BO-export logging
without changing advertised features or limits; its clean Android arm64 build
and static package checks pass. No build has been runtime-tested on a
Mali-G57 device. The 0.1.3 DMA-BUF experiment compiled and packaged from a
source tree matching the ordered patch stack; device-side validation remains
pending.

The selected Mesa base is `feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`
(`26.3.0-devel`). The patch stack is pinned to Noysz
`panvk-g99-jm` Test9 source commit
`7f28e47db6e50215fbe2935cecaf048f23d6dbfb` and is listed in
[`patches/fourfectvk-test9/series`](patches/fourfectvk-test9/series).
Test9 is the upstream snapshot's name; it was not a previous build in this
repository.

`build.sh` applies the 11 entries in `series`, including the 0.1.1 capability
patch, 0.1.2 diagnostics, and 0.1.3 DMA-BUF mapping patch. The 15
experimental candidate patches are separately ordered in `series-candidates`
and excluded from the default build.
The old 23-entry order was not valid from a clean checkout: the ZyqDiagnostics
patch depended on `initial_commit` added later by the memory candidate. The
new candidate order fixes source applicability. The candidate stack has not
been compiled or device-tested. The original 8-patch 0.1.0 core, the 9-patch 0.1.1
Diagnostic build, the 10-patch 0.1.2 Diagnostic build, and the 11-patch 0.1.3
DMA-BUF experiment compiled and packaged; physical-device validation remains
pending. See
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
The script fetches the pinned official Mesa commit, applies the diagnostic
core patch series and Android logging support, then builds
`libvulkan_panfrost.so`. Host and Android build files and the source checkout
are cached in `build-zyq-g57-0.1.3/` by default; `BUILD_DIR` changes that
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
The previous baseline package is
`dist/zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip`. The 0.1.1 diagnostic
package is `dist/ZyqDriversMali_G57_0.1.1_Diagnostic-26.3.0-devel.adpkg.zip`;
the 0.1.2 package is
`dist/ZyqDriversMali_G57_0.1.2_Diagnostic-26.3.0-devel.adpkg.zip`, and the
0.1.3 experiment is
`dist/ZyqDriversMali_G57_0.1.3_Experimental-26.3.0-devel.adpkg.zip`. Use
available packages only with a custom driver loader; none is a system-driver
replacement. Android emulators may not provide Mali-G57 hardware or the kbase
interface.

The 0.1.1 Diagnostic change prevents kbase from advertising
`VK_EXT_map_memory_placed` and its placed-unmap-reserve feature because the
current backend cannot remap a BO at an arbitrary guest address. It does not
implement guest-memory remapping or make applications requiring it usable.
Runtime validation requires a real Mali-G57 device and a loader selecting this
ICD; see the patch manifest for the current build and test status.

The 0.1.2 Diagnostic build added logcat diagnostics for placed map/unmap
requests, kbase mmap results, and the PanVK BO allocation, bind, and FD-export
stages. It preserves errno across logging and leaves capability reporting,
features, and limits unchanged. The existing Eden log is historical evidence
from an earlier `panvk 26.2.99` build; it is not runtime validation of 0.1.2.

The 0.1.1 diagnostic package passed ZIP integrity, metadata-provenance, and
ELF architecture checks. Its SHA-256 is
`c252ae2fabeb6aed256de208b125e790c4d26e5c49d6dbb94c3df64f54cbc54a`. The
source tree is `c115ce0dfc0efc9c594a49d77ed3d12fc9c2741a`; the detailed
build record is `build-zyq-g57-0.1.1/source-manifest.txt`. No Android device
was connected, so the loader, capability probe, rendering, and stability
remain untested.

## 0.1.2 Diagnostic build

The 0.1.2 patch adds diagnostics only. It retains the 0.1.1 behavior of not
advertising placed-memory mapping or placed-unmap reserve on kbase. It does
not implement guest remapping, change Vulkan feature/limit values, or claim
Peanuts Native or Eden compatibility.

- Build cache: `build-zyq-g57-0.1.2/`
- Output package: `dist/ZyqDriversMali_G57_0.1.2_Diagnostic-26.3.0-devel.adpkg.zip`
- Package SHA-256: `b7a0d245aae9a3610fb9e344e38acdcc1d280d7289aa7d3fbbae128aff4b3f51`
- Mesa commit: `feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`
- Patched source tree: `3203ad5720b7f2dc7c987997ac1e529a8e5b634b`
- Patch-stack digest: `sha256:58a827c785b59c06a059b323e77fec68732d7f3f9dd16c94be1e16f0ba869632`
- Source-manifest SHA-256: `fd15efbdb88ba6f9f5fbc36667408b02f286747902143e23ec8ee2ac378d41d3`
- NDK r27d (`27.3.13750724`), API 29, arm64-v8a, Meson 1.7.0,
  Ninja 1.11.1, Android Clang 18.0.4, glslang 15.1.0.
- Clean Android arm64 build, package ZIP integrity, metadata provenance, and
  ELF architecture checks passed. The placed-memory capability probe compiles
  for arm64.
- No Android device is connected; installability, loader behavior,
  capability-probe runtime, rendering, and stability remain untested.

## 0.1.3 DMA-BUF placed-memory experiment

The 0.1.3 patch maps placed guest-memory addresses through a DMA-BUF alias and
uses DMA-heap backing for host-visible kbase allocations when available.
Placed-map and external-memory export capabilities are conditional on that
backing. The build is experimental: compilation does not establish that the
target kernel supports the necessary DMA-BUF import, remap, and synchronization
behavior. Run `tests/check-placed-memory-remap.c` through the same custom
driver loader on Mali-G57; an exit status of 77 means the capability is not
advertised on that device.

- Build cache: `build-zyq-g57-0.1.3/`
- Output package:
  `dist/ZyqDriversMali_G57_0.1.3_Experimental-26.3.0-devel.adpkg.zip`
- Package SHA-256: `c0378ae75f75a5b550016fb864d2527f1455acbad34bb01b9316d5048975760d`
- Mesa source tree: `3619c519fc082aceb8f70bd14393caf6b504e137`
- Patch-stack digest: `sha256:e3e6d7f11dd1223c06574811cefc9632c325045bca34b78e9216f0b35dc723bc`
- Source-manifest SHA-256: `8f35e875fc129ce8501bac44e6cb6c8dc0c284f44429a53873d30225b4c057af`
- Changed-source Android arm64 compile/link, package ZIP, metadata, and ELF
  checks passed. The library used the existing configured Mesa Android build;
  its source tree was verified byte-for-byte against the clean 0.1.3 patch
  application. The separate clean host-tools build was not completed.
- No device-side validation is claimed until the placed-remap probe and the
  Peanuts Native readiness check pass on the target phone.

## 0.1.0 baseline build and ELF audit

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
