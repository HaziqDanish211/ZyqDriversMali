# ZyqDriversMali

Experimental Vulkan driver work targeting Mali-G57 MC2 GPUs, including the
Dimensity 6300 platform. “Non-root” means an application with a custom
Vulkan-driver loader can load the package; it does not replace Android's system
driver or make the driver available to every app.

## Source

The current `driver/` source is pinned to Mesa commit
[`5a07217f034b3e50d8c7c7794f97a2df1742613b`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/5a07217f034b3e50d8c7c7794f97a2df1742613b)
(`26.3.0-devel`). It was prepared from
[zenithblue-oss/panvk-kbase-android v26.3.1](https://github.com/zenithblue-oss/panvk-kbase-android/tree/panvk-kbase-v26.3.1),
commit `3c82008657f3edd44cc5fbed4c2f80f8a29c90fc`, using that release's strict
universal-tree preparation script (CSF v11 through patch 233 and JM work-in-progress
through patch 0175). The prepared upstream source base is commit
`0c5a31c445f11edeb909ff4e617da96ec66a096a` and reports patch level `p0175`;
Ziqu build and packaging changes are applied on top.
The upstream lock's patch-series hash was not relied on; this branch records the
exact prepared source commit instead.

The original source lineage includes
[JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk), imported at
commit `58f2c55854bd48b18df756edb11f187af9cd2fde`. Upstream notices remain in
`driver/`; see `driver/LICENSE`, `driver/LICENSES/`, `driver/licenses/` and
`driver/THIRD_PARTY_NOTICES.md`.

The Android package metadata identifies this distribution as **Ziquや**. Upstream
copyright and licensing notices are retained; project modifications and packaging
are maintained by HaziqDanish211 (Ziquや).

## Related projects

- [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android)
  supplies the Mesa 26.3/kbase source and patch series now used by this branch. Its
  `sources.lock` pins Mesa commit
  [`5a07217f034b`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/5a07217f034b),
  and its release README reports a Mali-G57 MC2 (Lenovo TB336FU) result of
  PanProbe 41/41. Its `g57-v9-jm` profile metadata separately describes an
  earlier standalone probe and says that profile was not part of the universal
  ICD. Treat the 41/41 report as evidence for that repository's reported
  release, not as validation of this project or the Dimensity 6300. Its
  kbase allocator uses dma-buf-backed host-visible memory for placed maps,
  with an Android HardwareBuffer/gralloc fallback when dma-heap is unavailable.
  This branch supports whole-allocation placed maps; `memoryMapRangePlaced` is
  not enabled, so placed subranges are not claimed.
  The BC emulation path decodes images when they leave the zero-initialized
  layout, included in the applied patch series:
  [jm-v9/031](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/patches/jm-v9/031-v9-jm-bc-emulation-decode-zero-initialized-images.patch)
  and
  [csf-v11/040](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/patches/csf-v11/040-bc-zero-initialized-decode.patch).
  These two patches concern BC texture emulation, not placed memory mapping.
- [faux123/panvk-faux123-driver-rg556](https://github.com/faux123/panvk-faux123-driver-rg556)
  is a useful Mali-G57 and Mesa 26.3.0-devel reference. Its README describes
  tests on an Anbernic RG556 with Mali-G57 MC4, but says its companion patch
  source is private. Those results cannot be reproduced from the public repo
  alone, and no faux123 source or binary is included here.

## Community references

The following links were shared as research and compatibility references. They
are not included as separate repositories or driver binaries. The zenithblue
patch series is the exception: it is part of the current source, and its
notices identify additional upstream code provenance.

- [FristOneRR/FristOneRR-Panvk-Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver)
  is a third-party driver release reference; this project builds and packages
  its own PanVK driver.
- [FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source)
  is credited by zenithblue as a source reference for parts of its JM/kbase
  implementation, which is included through the applied patch series. The
  FristOneRR tree's memfd export fallback is not a GPU dma-buf; this branch's
  placed-map path instead uses a dma-buf-backed allocation.
- [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native) and
  [Elphari97/peanuts-native-mali](https://github.com/Elphari97/peanuts-native-mali)
  are Peanuts Native probe and compatibility references. The Mali fork includes
  additional staging/shadow-buffer work; neither repository is part of this
  driver's source.
- [Mesa Panfrost documentation](https://docs.mesa3d.org/drivers/panfrost.html)
  is the upstream reference for Panfrost/PanVK status and support limitations.

### What the references establish

- The upstream support table does not list Vulkan conformance for Mali-G57.
  PanVK is experimental on unsupported GPUs; changing the Mesa version does not
  itself make a driver conformant or stable.
- Mesa `26.3.0-devel` is still a development version. The zenithblue project is
  useful evidence that a specific Mesa 26.3.0-devel commit plus its complete
  kbase patch series has been tested on one G57 MC2 tablet. It is not evidence
  that changing this project's version string or source base alone will fix
  Peanuts Native on the Dimensity 6300.
- The previous JimVulkan-based source was Mesa 27.0.0-devel. The latest
  published alpha5 package still uses that source; the current Mesa 26.3.0-devel
  working tree has not been released. The version number alone does not
  establish that Mesa 27 caused the Peanuts Native failure.
- Peanuts Native's probe exercises a normal device-address buffer, then checks
  placed remapping and preservation of its contents. The Mali fork adds
  staging/shadow-buffer compatibility work, but that is a runtime workaround,
  not evidence that PanVK's placed map works.

The new kbase path maps a host-visible dma-buf a second time at the placed
address, aliasing the same backing pages; ordinary kbase allocations cannot be
remapped this way. This matches the whole-allocation remap exercised by the
supplied Peanuts Native probe. The code path is now present in the pinned
source, but its result on the target phone remains unknown until tested there.

## Build

Follow the host dependency instructions in [`driver/README.md`](driver/README.md),
then run:

```sh
cd driver
./build.sh "$ANDROID_NDK_HOME"
```

The Android package is written to `driver/dist/`. The build requires the Android
NDK and the host LLVM/Mesa tools listed upstream.

## Current build

The latest published build is `v0.1.0-alpha5`, an experimental 64-bit ARM
Android package for Vulkan 1.3.363 (minimum Android API 29 / Android 10):

- [PanVK alpha5 release](https://github.com/HaziqDanish211/ZyqDriversMali/releases/tag/v0.1.0-alpha5)
- Asset: `mali-panvk-27.0.0-devel-v0.1.0-alpha5.zip`
- SHA-256: `e1402df9473cf0fa723afdf5152df93d48b8f8c0df3113e29fefc58763e34f3e`

That published alpha5 package uses Ziquや metadata and the previous Mesa 27
source. It is a generic PanVK/kbase build, not a device-tuned build. The current
Mesa 26.3.0-devel source is not yet included in a release.

## Testing status

This project build has not been tested on any physical device. Compatibility
with the target device's `mali_kbase` interface, gralloc behavior and custom
driver loader still needs verification before compatibility can be claimed.
Emulator support and game performance are app- and game-specific.

Peanuts Native is **not confirmed fixed**. The latest supplied readiness report
showed the placed-map extension, but the guest-buffer remap probe failed with
`VK_ERROR_MEMORY_MAP_FAILED` (`-5`; this is a Vulkan result, not errno `EIO`).
The new Mesa 26.3 source has a dma-buf alias path for this whole-allocation
remap, but it has not yet passed the readiness probe on a physical device.
The alpha5 package's earlier experimental AHardwareBuffer path was not
device-validated. The cause of the reported black screen is also unconfirmed.
Do not treat either build as Peanuts Native-compatible until device testing
demonstrates otherwise.