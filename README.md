# ZyqDriversMali

Experimental Vulkan driver work targeting Mali-G57 MC2 GPUs, including the
Dimensity 6300 platform. “Non-root” means an application with a custom
Vulkan-driver loader can load the package; it does not replace Android's system
driver or make the driver available to every app.

## Source

`driver/build.sh` fetches Mesa commit
[`5a07217f034b3e50d8c7c7794f97a2df1742613b`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/5a07217f034b3e50d8c7c7794f97a2df1742613b)
(`26.3.0-devel`) and applies the universal kbase patch profile from
[zenithblue-oss/panvk-kbase-android `panvk-kbase-v0.1.0-rc4`](https://github.com/zenithblue-oss/panvk-kbase-android/tree/panvk-kbase-v0.1.0-rc4),
commit `5b87b74d3e2580d5816e7f2c629f6f016a462f28`. The profile combines the
v9 job-manager backend with the supported CSF and Bifrost paths.

This is a deliberate major-version downgrade from Mesa 27.0.0-devel to
26.3.0-devel: Mesa 27 is still experimental and was considered too unstable as
the base for this build. Mesa 26.3 is also a development version, so this
change is a more conservative source choice, not a claim that the resulting
driver is stable.

The checked-in `driver/src/` remains the previous prepared source snapshot;
`build.sh` rebuilds from the pinned upstream sources under `build-rc4/`.
The additional 49 downstream patches described in the request were not
provided as source files, so they are not represented as applied code or
included in this build.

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
  supplies the pinned Mesa 26.3/kbase patch series. Its RC3 release reports
  PanProbe 38/38 on a Mali-G57 MC2 (Lenovo TB336FU); that is evidence for its
  release only, not validation of this project or the Dimensity 6300. The rc4
  patch profile enables whole-allocation placed maps; placed subranges are not
  claimed. The BC emulation path decodes images when they leave the
  zero-initialized layout, included in the applied patch series:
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
  build is a major-version downgrade, chosen because Mesa 27 remains
  experimental and was considered too unstable as the base for this build.
  This choice does not establish that Mesa 27 caused the Peanuts Native failure.
- Peanuts Native's probe exercises a normal device-address buffer, then checks
  placed remapping and preservation of its contents. The Mali fork adds
  staging/shadow-buffer compatibility work, but that is a runtime workaround,
  not evidence that PanVK's placed map works.

The rc4 build uses the upstream kbase profile and does not include the
unavailable downstream patch bundle. Its device behavior remains unknown until
the resulting package is tested on the target phone.

## Build

Follow the host dependency instructions in [`driver/README.md`](driver/README.md),
then run:

```sh
cd driver
./build.sh "$ANDROID_NDK_HOME"
```

The Android `.adpkg.zip` is written to `driver/dist/` and contains
`libvulkan_panfrost.so`, `meta.json`, and `LICENSES.txt`. The build requires
Android NDK r27d (27.3.13750724) and the host dependencies listed in
[`driver/README.md`](driver/README.md).

## Current build

The latest build is `v0.1.0-alpha9`, an experimental 64-bit ARM Android
package for Vulkan 1.3.363 (minimum Android API 29 / Android 10):

- [PanVK alpha9 release](https://github.com/HaziqDanish211/ZyqDriversMali/releases/tag/v0.1.0-alpha9)
- Asset: [mali-panvk-26.3.0-devel.adpkg.zip](https://github.com/HaziqDanish211/ZyqDriversMali/releases/download/v0.1.0-alpha9/mali-panvk-26.3.0-devel.adpkg.zip)
- SHA-256: `1aa2546a9d628c839b9e89ace4e1638ba65e6dd230ba9dc0c1d062780468c473`

This package is built from Mesa 26.3.0-devel with the pinned zenithblue kbase
rc4 patch series and the `g615-v11-csf` profile. The 49 additional downstream
patches mentioned for this build were not supplied and are not included.
Alpha9 keeps the embedded `meta.json` below Peanuts Native's 64 KiB import
limit; license texts are in the separate `LICENSES.txt` archive entry.

## Runtime diagnostics

The alpha9 Android package writes Mesa diagnostic messages by default to
`Download/logdriverszyq/mesa_log_<app>_<time>.txt` while keeping them available
in Android logcat. If Android denies access to `Download`, logging falls back
to logcat. `MESA_LOG_FILE`, `MESA_LOG_FILE_AUTO`, or `MESA_LOG` can override
this default. The periodic `panvk_memtrack_<app>_<time>.txt` reporter remains
in the checked-in source snapshot but is not yet part of the rc4 release build.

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