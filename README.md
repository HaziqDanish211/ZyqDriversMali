<div align="center">
  <h1>⚡ ZyqDriversMali</h1>
  <p><strong>Mali-G57 PanVK Vulkan experiments</strong></p>
  <p>Valhall v9 · Android kbase · Job Manager</p>
  <p>
    <img alt="GPU Mali-G57" src="https://img.shields.io/badge/GPU-Mali--G57-42d392?style=for-the-badge">
    <img alt="Backend kbase JM" src="https://img.shields.io/badge/BACKEND-kbase%20JM-5686ff?style=for-the-badge">
    <img alt="Mesa 26.3.0-devel" src="https://img.shields.io/badge/MESA-26.3.0--devel-b66cff?style=for-the-badge">
    <img alt="Experimental" src="https://img.shields.io/badge/STATUS-EXPERIMENTAL-ffb454?style=for-the-badge">
  </p>
  <p>
    <a href="#project">Project</a> ·
    <a href="#scope">Scope</a> ·
    <a href="#baseline-delivered">Baseline status</a> ·
    <a href="#patch-baseline">Patch baseline</a> ·
    <a href="#build">Build</a> ·
    <a href="#validation">Validation</a> ·
    <a href="#emulator-targets">Emulator targets</a> ·
    <a href="#reference-audit">Reference audit</a> ·
    <a href="#credits">Credits</a>
  </p>
</div>

---

> [!IMPORTANT]
> ZyqDriversMali is an experimental project, not a ready-to-install driver or
> replacement for the Android system driver. The patches are separated into
> core and candidate series, but this baseline has not been validated as stable
> on a physical Mali-G57 device.

## Project

**ZyqDriversMali** explores a Mesa-based **PanVK** Vulkan build for the
**Mali-G57** on Android. The technical target is a Valhall v9 GPU using the
Android kernel's **kbase Job Manager (JM)** interface.

| Component | Project target |
|---|---|
| GPU | Mali-G57 only |
| Mesa driver | PanVK / Panfrost |
| Kernel interface | Android kbase Job Manager |
| Android build | arm64-v8a · API 29 |
| Initial goal | Build a Vulkan ICD for controlled testing |

The first goal is a build with traceable source provenance, followed by
verifying Vulkan loading and basic rendering on real hardware. A successful
build does not guarantee that every application or emulator will work.

## Scope

This project focuses on the **Mali-G57 + kbase JM** path. It is not a universal
driver for all Mali GPUs, and does not assume that the **CSF** path used by
GPUs such as Mali-G710/G720 is compatible with this target.

The project is organized into these layers:

1. **Mesa/PanVK** — Vulkan driver and compiler foundation.
2. **G57 profile** — Valhall v9 and Job Manager.
3. **Android kbase** — kernel-driver interface and device management.
4. **ICD package** — Android output for a compatible custom-driver loader.
5. **Application testing** — only after driver loading and basic rendering
   are verified.

Custom-driver loader compatibility depends on the application/emulator and
device. This package cannot replace the Android system driver.

## Baseline delivered

The current G57 0.1.0-devel package is a **statically verified experimental
build**, not a runtime-validated driver:

- Mesa is pinned to `feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`; the selected
  JM patch source and each patch's SHA-256 are recorded in the manifest.
- Eight provisional core patches are applied and built. Fifteen additional
  patches are kept in a separate candidate series and are not included.
- The core stack includes targeted build and compatibility changes for
  Panfrost CLC helper shader arrays, Bifrost `read_invocation`, and avoiding
  unavailable Panthor fallbacks in the kbase-only configuration.
- The Android arm64 Vulkan ICD package records its Mesa source tree, patch
  digest, and build-toolchain identity. Static checks confirmed its AArch64
  ELF format, Vulkan ICD entry points, and Android system-library dependencies.
- The package name is neutral; its metadata and this project documentation
  explicitly retain the **Experimental** status.

The patch and build evidence is documented in the
[`baseline manifest`](driver/patches/fourfectvk-test9/manifest.txt). No
Mali-G57 device was available for loader, Vulkan runtime, rendering, or
emulator testing.

## Patch baseline

The baseline uses Mesa commit
[`feeadb5f55f4ba14a5c5ddc84ba20177e419cffb`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/feeadb5f55f4ba14a5c5ddc84ba20177e419cffb)
(`26.3.0-devel`) and patch-source commit
[`7f28e47db6e50215fbe2935cecaf048f23d6dbfb`](https://github.com/Noysz/panvk-g99-jm/commit/7f28e47db6e50215fbe2935cecaf048f23d6dbfb).

| Status | Count | Meaning |
|---|---:|---|
| Provisional core | 8 | Applied in order and compiled into the Android package; physical-device validation is still required before it can be considered stable |
| Candidates | 15 | Excluded from the default build; includes the 14 original candidate patches and a dependent ZyqDiagnostics patch |

Patch order, SHA-256 digests, dependencies, and source-application evidence
are recorded in
[`driver/patches/fourfectvk-test9/manifest.txt`](driver/patches/fourfectvk-test9/manifest.txt).
The core and candidate series have digests
`ec08734107cb4df4ebfda3b85d1db2a98c23cd9edf9a09fada6355d63924cafe` and
`9dbfb59ba09198c0a5e4e33cdc4ee55dfc4d3bf6c97772adf5d4986eb970f172`,
respectively.

Successful patch application verifies that the patches apply to the source in
that order. A clean Android arm64 build of the 8-patch core has now completed;
that does **not** prove Vulkan conformance, runtime loading, performance,
stability, or game compatibility. Candidate patches remain separate until
they are reviewed and tested independently.

## Build

Build prerequisites and details are documented in
[`driver/README.md`](driver/README.md). To start a build with a new cache
directory:

```sh
cd driver
BUILD_DIR=build-zyq-g57-alpha-0.1.0-fresh \
BUILD_JOBS=4 \
./build.sh "$ANDROID_NDK_HOME"
```

`BUILD_JOBS` controls the number of compiler workers; lower it if the host
runs short on memory. The build script pins Mesa and the core patch series,
then records the source-tree ID, patch digest, NDK, API level, compiler, and
build options in `source-manifest.txt`. The clean four-worker build completed
and generated
[`zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip`](driver/dist/zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip).
Its metadata records Mesa source tree
`33a42a6dd8e3421826ff053f5b33ca4dde68f6bb` and patch/build input digest
`53f269379fd75e86d9567328715c91cacfe8613cd562a5243e62e37be8a9ce03`.
Older packages in `driver/dist/` are not evidence that the current baseline
was built.

## Validation

Remaining validation sequence:

1. Install only through a compatible custom-driver loader on a Mali-G57 device.
2. Verify loader → ICD → Vulkan device → renderer → basic rendering.
3. Record crashes, visual artifacts, synchronization issues, and stability.
4. Only then test one Switch emulator at a time.

This baseline has not been validated on a physical device. Compatibility with
Suyu, Lemon, Eden, or other applications must not be assumed just because the
package builds.

## Emulator targets

Emulator compatibility is a future test target, not a feature claim for the
current package. After driver loading and a basic Vulkan render are verified on
a real Mali-G57 device, the initial Switch-emulator candidates are
[Suyu](https://github.com/suyu-emu) and
[Lemon](https://github.com/Ghael-V/Lemon-Project). Later comparisons may
include [Eden](https://github.com/eden-emulator),
[Sakura](https://github.com/911TOAST/Sakura), and
[Hokkaido](https://github.com/pavelgajdo/Hokkaido).

[Peanuts Native](https://github.com/igawa6/peanuts-native), especially
[issue #20](https://github.com/igawa6/peanuts-native/issues/20), is a useful
reference for Vulkan readiness diagnostics; it is not a Switch-emulator target
or evidence that this driver works. None of these projects' reports or
compatibility claims validate ZyqDriversMali. See the
[`reference-project audit`](docs/reference-projects.md) for scope and evidence
boundaries.

## Reference audit

See [`docs/reference-projects.md`](docs/reference-projects.md) for notes on
related emulator projects and an evidence-based audit of ZyqDriversMali's
reproducibility, Android packaging, Vulkan validation, GPU scope, and runtime
test status.

## Credits

These repositories provide the foundation and references for this project:

| Source | Use / credit |
|---|---|
| [Mesa](https://gitlab.freedesktop.org/mesa/mesa) | Upstream source and PanVK/Panfrost foundation. |
| [Noysz/panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm) | Source of the JM patch stack pinned for these experiments. |
| [mexicanbr0auth/mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57) | Reference for G57-specific PanVK and kbase JM work. |
| [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android) | Reference for Android/kbase integration, packaging, and architecture profiles. |

These credits do not mean that all repositories have been merged into this
build, nor that their test results validate ZyqDriversMali. See
[`driver/THIRD_PARTY_NOTICES.md`](driver/THIRD_PARTY_NOTICES.md) for third-party
notices and license information.

---

<div align="center">
  <sub>Maintained by <a href="https://github.com/HaziqDanish211">HaziqDanish211 (Zyq)</a> · Experimental project · Mali-G57 only</sub>
</div>
