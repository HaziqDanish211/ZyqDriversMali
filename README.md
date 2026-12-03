# ZyqDriversMali

Experimental, non-root-loadable Vulkan driver work for the Samsung Galaxy A07 5G
(Dimensity 6300, Mali-G57 MC2). “Non-root” means an application with a custom
Vulkan-driver loader can load the package; it does not replace Android's system
driver or make the driver available to every app.

## Source

The initial source base is [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk),
imported at commit `58f2c55854bd48b18df756edb11f187af9cd2fde` under `driver/`.
Its PanVK/kbase implementation already targets Mali-G57. Upstream code and
third-party notices remain in `driver/`; see `driver/LICENSE`, `driver/LICENSES/`
and `driver/THIRD_PARTY_NOTICES.md`.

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

The first build completed successfully as a 64-bit ARM Android package for
Vulkan 1.3.363 (minimum Android API 31):

- [PanVK package](driver/dist/mali-panvk-27.0.0-devel.zip)
- SHA-256: `56fe524f703d02ecb61371b8a481f75c5fe7fe5c14df31f0d2642cd1b6c8cca0`

This is the upstream generic PanVK/kbase build, not a device-tuned A07 driver.
Its archive includes the upstream metadata and notices.

## Device status

The imported source reports tests on other Mali-G57 devices, not this Samsung
model. No A07 5G build has been tested on-device yet. The kernel's `mali_kbase`
interface, gralloc behavior and the chosen app's custom-driver loader must be
verified on the target phone before claiming compatibility. Emulator support
and game performance are app- and game-specific. This environment has no A07
device attached, so on-device tests have not been run.