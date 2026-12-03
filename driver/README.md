# PanVK Android port for Mali-G57

This is an experimental Android kbase build targeting Mali-G57 (Valhall v9,
job manager). It has been compiled and packaged for Android API 29, but has not
been run on physical hardware. The package is for cautious testing only.

The JimVulkan/Mesa source retains its Bifrost and CSF code, but this project
only ports the v9 JM path. The other GPU architectures and the requested Vulkan
bug fixes are not claimed as supported or device-tested.

## Building

The build requires Linux or WSL, network access, and:

| Tool | Version / notes |
|---|---|
| Android NDK | r27d (`27.3.13750724`), API 29 arm64 compiler |
| Meson | 1.4.0 or newer |
| Ninja | Recent version |
| Python 3 | With `mako`, `packaging`, and `pyyaml` |
| `glslangValidator` | 12.2 or newer |
| LLVM, clang, libclc, SPIR-V LLVM translator | Matching major versions; LLVM 18.1.3 was used for the validated build |

On Ubuntu, the corresponding package names include:

```sh
sudo apt install meson ninja-build glslang-tools pkg-config python3-mako \
    python3-packaging python3-yaml llvm-18-dev libclang-18-dev clang-18 \
    libclc-18-dev libllvmspirvlib-18-dev
```

Then run:

```sh
./build.sh /path/to/android-ndk-r27d
```

The NDK path may instead be set in `ANDROID_NDK_HOME` or `ANDROID_NDK_ROOT`.
The script pins JimVulkan/Mesa commit
`fb3b49d016544c19d83e558462f2d29470e77c28`, applies
[`patches/jimvulkan-g57-v9.patch`](patches/jimvulkan-g57-v9.patch), and builds
`libvulkan_panfrost.so`. Host and Android build files and the source checkout
are cached in `build-jimvulkan-g57/` by default; `BUILD_DIR` changes that
location, and `MESA_DIR` can select an existing checkout.

The shared library is written to
`build-jimvulkan-g57/build-android/src/panfrost/vulkan/libvulkan_panfrost.so`.
The `.adpkg.zip` is written to
`dist/mali-panvk-g57-jm-26.3.0-devel.adpkg.zip`. Use it only with a custom
driver loader; it is not a system-driver replacement. Android emulators may not
provide Mali-G57 hardware or the kbase interface. Driver loading, game launch,
rendering, and stability remain untested.

## Android logs

Mesa diagnostics are written to
`Download/logdriverszyq/mesa_log_<app>_<time>.txt` and Android logcat. If
Android cannot create the file, logcat remains available. The GPU memory
reporter (`panvk_memtrack_<app>_<time>.txt`) is not part of this build.

## Licensing

Project-specific changes are MIT licensed in [`LICENSE`](LICENSE). JimVulkan,
Mesa, and Mesa-derived files retain their per-file notices. Android stub
headers are Apache-2.0; the kbase userspace interface retains its
GPL-2.0-with-Linux-syscall-note notice. See
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md), Mesa's `licenses/`, and
`LICENSES/`.

This project is not affiliated with or endorsed by Arm, MediaTek, Google, or
the Mesa project.
