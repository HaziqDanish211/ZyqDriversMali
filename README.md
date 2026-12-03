# ZyqDriversMali

Experimental Vulkan driver work targeting Mali-G57 MC2 GPUs, including the
Dimensity 6300 platform. “Non-root” means an application with a custom
Vulkan-driver loader can load the package; it does not replace Android's system
driver or make the driver available to every app.

## Source

The initial source base is [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk),
imported at commit `58f2c55854bd48b18df756edb11f187af9cd2fde` under `driver/`.
Its PanVK/kbase implementation already targets Mali-G57. Upstream code and
third-party notices remain in `driver/`; see `driver/LICENSE`, `driver/LICENSES/`
and `driver/THIRD_PARTY_NOTICES.md`.

The Android package metadata identifies this distribution as **Ziquや**. Upstream
copyright and licensing notices are retained; project modifications and packaging
are maintained by HaziqDanish211 (Ziquや).

## Related projects

- [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android)
  is a valuable PanVK/kbase implementation and patch-series reference. Its
  published patch stack is pinned to Mesa 26.3.0-devel, while this build uses
  Mesa 27.0.0-devel, so its patch stack is not applied wholesale. The BC
  emulation path now decodes images when they leave the zero-initialized layout,
  adapted to this tree from zenithblue patches
  [jm-v9/031](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/patches/jm-v9/031-v9-jm-bc-emulation-decode-zero-initialized-images.patch)
  and
  [csf-v11/040](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/patches/csf-v11/040-bc-zero-initialized-decode.patch).
- [faux123/panvk-faux123-driver-rg556](https://github.com/faux123/panvk-faux123-driver-rg556)
  is a useful Mali-G57 driver and testing reference. Its public repository
  describes the build source and patch companion as private, so no faux123
  source code is included here.

## Community references

The following links were shared as research and compatibility references. They
are not project dependencies, and their driver binaries or source changes are
not included in this repository:

- [FristOneRR/FristOneRR-Panvk-Driver](https://github.com/FristOneRR/FristOneRR-Panvk-Driver)
  is a third-party driver release reference; this project builds and packages
  its own PanVK driver.
- [FristOneRR-Admin/FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source)
  was reviewed for its PanVK/kbase and dma-buf approach. Its implementation
  has not been copied into this project.
- [igawa6/peanuts-native](https://github.com/igawa6/peanuts-native) and
  [Elphari97/peanuts-native-mali](https://github.com/Elphari97/peanuts-native-mali)
  are Peanuts Native probe and compatibility references. The Mali fork includes
  additional staging/shadow-buffer work; neither repository is part of this
  driver's source.
- [Mesa Panfrost documentation](https://docs.mesa3d.org/drivers/panfrost.html)
  is the upstream reference for Panfrost/PanVK status and support limitations.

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

The latest build completed successfully as a 64-bit ARM Android package for
Vulkan 1.3.363 (minimum Android API 29 / Android 10):

- [PanVK package](driver/dist/mali-panvk-27.0.0-devel.zip)
- SHA-256: `3154984e143983cd43efd7a240f56c016edfc7dbeed8430df42e1ce59f853abe`

The package uses Ziquや metadata and includes placed subrange mapping support.
It is a generic PanVK/kbase build, not a device-tuned build.

## Testing status

This project build has not been tested on any physical device. Compatibility
with the target device's `mali_kbase` interface, gralloc behavior and custom
driver loader still needs verification before compatibility can be claimed.
Emulator support and game performance are app- and game-specific.

Peanuts Native is **not fixed yet**. The latest supplied readiness report showed
the placed-map extension, but the guest-buffer remap probe failed with
`VK_ERROR_MEMORY_MAP_FAILED` (`-5`; this is a Vulkan result, not errno `EIO`).
An experimental AHardwareBuffer/dma-buf path has been added and Android builds
successfully, but it has not passed Peanuts Native's readiness probe on a
physical device. The issue remains unresolved, and the cause of the reported
black screen is not confirmed. Do not treat this build as Peanuts Native
compatible until device testing demonstrates otherwise.