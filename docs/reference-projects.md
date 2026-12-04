# Reference projects and ZyqDriversMali audit

**Audit date:** 2026-12-04
**Scope:** Public project documentation/metadata, this repository's build and
packaging code, the generated G57 0.1.0 package, and available runtime evidence.
This is not a line-by-line source audit of the referenced projects.

The projects below are references for specific workflows or test cases. They
are not dependencies of ZyqDriversMali, and their builds or test results do
not validate this driver.

## Reference project notes

| Project | Useful reference | Boundary / evidence |
|---|---|---|
| [Eden](https://git.eden-emu.dev/eden-emu/eden) ([repository explorer](https://git.eden-emu.dev/explore/repos), [GitHub organization](https://github.com/eden-emulator)) | Emulator-side Android integration and custom-driver loading are worth investigating when planning a future test. | The GitHub organization page is not the primary source repository or a specific Android build guide. Cite the relevant upstream documentation before relying on build-tool claims. Eden is a test target, not a driver source. |
| [Lemon](https://github.com/Ghael-V/Lemon-Project) | Its README documents Android/Mali work, BCn-to-ASTC/EAC handling, and per-GPU experimental PanVK downloads. This is useful for studying GPU matching and application-side format workarounds. | The README lists PanVK downloads for Mali-G615, G720, and G52—not G57. Its Mali support does not establish support for this package or GPU. |
| [Sakura](https://github.com/911TOAST/Sakura) | An Android Suyu fork explicitly focused on Mali/MediaTek. Its documented Mali targets and GPU-specific tuning make it a useful emulator-side comparison. | Sakura is an emulator fork, not a Mesa/PanVK driver source. Its behavior and performance are not evidence for ZyqDriversMali. |
| [Hokkaido](https://github.com/pavelgajdo/Hokkaido) | Its shared GPU-driver manager across its two engines is a possible packaging/UX reference. | Hokkaido describes itself as a Switch 2 emulator, focused initially on Exynos/Xclipse. Its Mali-G2-Ultra/PanVK mention is a user report involving another PanVK build—not G57 validation. |
| [Suyu current repository](https://github.com/suyu-emu/suyu-main) and [suyu-v0.0.4](https://github.com/suyu-emu/suyu-v0.0.4) | Specific repositories provide Android build and packaging examples. | The organization page alone is too broad to support build claims. The current and older repositories have different workflows; cite the exact version/repository being discussed. Neither is a driver dependency. |
| [Peanuts Native](https://github.com/igawa6/peanuts-native), especially [issue #20](https://github.com/igawa6/peanuts-native/issues/20) | Its readiness report is a useful example of checking actual Vulkan operations and application requirements, not only advertised extensions. | Issue #20 reports a Mali-G720 MC7 using the stock system driver (`driver.custom=` is empty). It reports missing `VK_EXT_map_memory_placed` and a failed memory-alias/export probe. This is not a PanVK or Mali-G57 test. The placed-memory requirement is application-specific; it is not a universal Vulkan baseline to advertise or implement blindly. Peanuts Native is an application/runtime, not a graphics-driver project. |

### How to use these references

- Prefer the upstream source repository and version-specific documentation over
  an organization landing page, mirror, search-result snippet, or user report.
- Attribute user-submitted hardware results as reports, not verified support.
- Keep emulator workarounds in the emulator layer unless a driver defect is
  independently demonstrated.
- Review each project's license and preserve notices before adapting code.
- Do not use third-party screenshots without confirming their source and
  permission. The reference links above are sufficient for this document.

## ZyqDriversMali audit

### Build reproducibility

**Status: source provenance is pinned and recorded; byte-for-byte
reproducibility has not been demonstrated.**

- `driver/build.sh` pins Mesa commit
  `feeadb5f55f4ba14a5c5ddc84ba20177e419cffb` and Noysz patch-source commit
  `7f28e47db6e50215fbe2935cecaf048f23d6dbfb`.
- The default build applies eight ordered core patches. Fifteen candidate
  entries are excluded from the build. Their order and per-patch hashes are in
  [`../driver/patches/fourfectvk-test9/manifest.txt`](../driver/patches/fourfectvk-test9/manifest.txt).
- The clean Android arm64 build completed with four workers using NDK r27d,
  API 29, Meson 1.7.0, Ninja 1.11.1, Android Clang 18.0.4, and glslang 15.1.0.
- The source manifest records the patched Git tree ID, patch/build-input
  digest, compiler versions, and build options. The package metadata carries
  the same source-tree ID and build-input digest.
- The package SHA-256 is
  `190cb3a7e245a37fc9767d90166d342a1abae2613fc718357fea4f1475a73833`.
- Only one successful clean build has been recorded. A second independent
  build comparison, a locked host environment, and byte-identical package
  output have not been established.

**Next:** preserve the source manifest and build log with each release. Add a
repeat-build check or pinned container/CI environment before claiming
reproducible binaries.

### Android packaging

**Status: package metadata and static ELF structure are checked; Android
loader compatibility is unverified.**

- The G57 0.1.0 `.adpkg.zip` contains `meta.json`, `libvulkan_panfrost.so`, and
  `LICENSES.txt`. Metadata identifies Mali-G57, Valhall v9 JM, Android API 29,
  and `android-aarch64-bionic`.
- The packaged library is a stripped ELF64 little-endian AArch64 shared object
  with SONAME `libvulkan_panfrost.so` and the Vulkan ICD loader entry points.
- Its `DT_NEEDED` entries are Android system libraries:
  `libhardware.so`, `libnativewindow.so`, `libm.so`, `libdl.so`, and `libc.so`.
- The ELF RUNPATH is `$ORIGIN/../../android_stub`, but the package does not
  contain that directory. Resolution through a particular custom loader's
  namespace has not been tested.
- No device was attached during this audit. No install/uninstall or loader
  selection test was performed.

**Next:** test the exact package with one supported custom-driver loader on a
physical G57 device. Capture which library was loaded and confirm its resolved
dependencies before diagnosing Vulkan behavior.

### Vulkan validation

**Status: compile and static ICD checks passed; no Vulkan runtime or rendering
test has passed in this repository.**

- The build produced `libvulkan_panfrost.so`; the ICD entry points and package
  metadata were inspected.
- No ZyqDriversMali-owned Vulkan smoke test or device-test harness was found
  in this audit. Mesa's bundled tests are not a substitute for testing this
  Android package on the target device.
- No `vkCreateInstance`, physical-device enumeration, `vkCreateDevice`,
  allocation, queue submission, synchronization, or render result has been
  captured from a Mali-G57 device.
- No Vulkan CTS result or emulator/game result exists for this package.
- Issue #20's `VK_EXT_map_memory_placed` check is relevant only where an
  application requires that specific behavior. Extension presence alone is
  not proof that mapping, export/aliasing, or rendering works.

**Next:** add or use a small device-side smoke test that records loader choice,
ICD, GPU name/ID, instance/device creation, queue submission, memory
allocation, synchronization, and a rendered image. Keep feature reporting
honest; do not claim unsupported extensions to pass an application check.

### Mali-specific scope

**Status: project profile and package target Mali-G57 + kbase JM; hardware
selection and compatibility are not device-verified.**

- Build configuration selects Panfrost's `kbase` kernel backend; package
  metadata labels the target `Mali-G57` and profile `g57-v9-jm`.
- This is a G57-focused build target, not a claim that every Mali GPU—or every
  Valhall v9 device—works with it.
- The build's kbase selection does not prove that the target phone exposes a
  compatible kernel interface or that the ICD will identify the GPU correctly.
- G52, G615, G720, G710, G2-Ultra, and Xclipse reports in reference projects
  are not validation for this G57 package.

**Next:** record the exact device model, GPU name/ID, Android version, kernel
driver/interface, and loader path during the first hardware test. Keep
support claims restricted to combinations that have actually passed.

### Runtime evidence ladder

| Stage | Evidence | Current status |
|---|---|---|
| 1. Source application | Eight core patches apply in order to the pinned Mesa source; the candidate series was separately applied in its audited dependency order. | **Passed** |
| 2. Compilation | Clean Android arm64 PanVK build using the core series. | **Passed** |
| 3. Package/static audit | G57 0.1.0 package created; source-tree/build digest match; ELF architecture, dependencies, and ICD entry points inspected. | **Passed** |
| 4. Loader and Vulkan device | Package selected by a custom loader; instance/device/queue creation on G57. | **Not tested** |
| 5. Memory, synchronization, smoke rendering | Real allocation/submission and rendered output on G57. | **Not tested** |
| 6. Emulator/game compatibility | One identified emulator and workload, with logs and reproducible settings. | **Not tested** |

Do not describe a stage as passed based on evidence from an earlier stage.
Compilation is not runtime loading; loader selection is not rendering; a smoke
render is not game compatibility or stability.

## Baseline artifacts

- Patch and source-application manifest:
  [`../driver/patches/fourfectvk-test9/manifest.txt`](../driver/patches/fourfectvk-test9/manifest.txt)
- Build instructions and ELF notes:
  [`../driver/README.md`](../driver/README.md)
- Current package:
  [`../driver/dist/zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip`](../driver/dist/zyqdriversmali-g57-0.1.0-26.3.0-devel.adpkg.zip)
- The package and source manifest identify patched Mesa tree
  `33a42a6dd8e3421826ff053f5b33ca4dde68f6bb`.
