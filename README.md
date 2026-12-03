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
- SHA-256: `ea59b28feb233ccd3af501ad18af011df7df7aa6f58d6c28d74cc4a00e250965`

This is the upstream generic PanVK/kbase build, not a device-tuned A07 driver.
Its archive includes the upstream metadata and notices.

## Device status

The imported source reports tests on other Mali-G57 devices, not this Samsung
model. No A07 5G build has been tested on-device yet. The kernel's `mali_kbase`
interface, gralloc behavior and the chosen app's custom-driver loader must be
verified on the target phone before claiming compatibility. Emulator support
and game performance are app- and game-specific. This environment has no A07
device attached, so on-device tests have not been run.