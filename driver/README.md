# PanVK for Mali on kbase

A port of Mesa's PanVK Vulkan driver to Arm Mali GPUs on stock Android, based on Mesa
26.3.0-devel with the zenithblue-oss kbase patch series. It runs on the kernel driver the phone
already has (Arm's kbase, `/dev/mali0`), so it
needs no root and no custom kernel.

This Ziqu build is experimental and has not been tested on a physical device. In particular,
Mali-G57 MC2 / Dimensity 6300 compatibility is unverified. The device names and test statuses below
are reports from the upstream source lineage, not validation of this build.

## Supported GPUs

| Architecture | GPUs | Vulkan | Status |
|---|---|---|---|
| Bifrost (job manager) | Mali-G31, G51, G52, G71, G72, G76 | 1.4 (1.3 on GPUs with fewer than 8 colour attachments, such as the G71) | tested on G76, G72, G52 |
| Valhall, first generation (job manager) | Mali-G57, G68, G77, G78 | 1.4 | tested on G57, G68, G77, G78 |
| Valhall and 5th generation with the command stream frontend | Mali-G610, G710, G615, G715, G720, Immortalis-G925, Mali-G1-Ultra | 1.4 | tested on G720, G925 and G1-Ultra, and on a G615 by a tester; G610, G710 and G715 untested |

Devices it was tested on: Galaxy S10e (G76, Exynos 9820), Galaxy Tab S6 Lite (G72, Exynos 9611),
Galaxy A31 (G52, MediaTek Helio P65), Galaxy A15 and Tab A11 (G57, MediaTek Helio G99), Galaxy A35,
Tab S9 FE and Tab S9 FE+ (G68, Exynos 1380), Galaxy S20 and S20 Ultra (G77, Exynos 990), Galaxy
S21 (G78, Exynos 2100), Galaxy Tab S10+ and Tab S10 Ultra (Immortalis-G720, MediaTek Dimensity
9300+), Galaxy Tab S11 (Immortalis-G925, MediaTek Dimensity 9400+), Galaxy Tab S12+ (Mali-G1-Ultra,
MediaTek), and a tester's G615 phone.

## What works

- Vulkan 1.4 through the kbase job or command stream interface (1.3 on the smallest Bifrost GPUs).
- Geometry shaders, tessellation and transform feedback, which these GPUs do not have in hardware,
  emulated with compute jobs. Indirect, indexed, instanced and multi-draw calls work with them,
  and so do transform feedback queries.
- `VK_EXT_robustness2` with null descriptors (which DXVK and zink require) and geometry shader
  vertex streams: Direct3D 9, 10 and 11 through DXVK, and OpenGL through zink.
- Direct3D 12: on Valhall, everything vkd3d-proton requires, plus `VK_EXT_descriptor_heap`; on
  Bifrost, Wine's own d3d12 (upstream vkd3d) at feature level 11_0.
- BCn textures: emulated where the GPU does not decode them (BC4-BC7 on the G52, which decodes
  BC1-BC3; all of them on the G76, which decodes none), native where it does.
- Timestamp queries on every GPU, and pipeline statistics queries (counted on the CPU, for direct
  draws and dispatches).
- 16-bit arithmetic for `mediump` / `RelaxedPrecision` shader code.
- A disk shader cache, kept next to the driver (or in `$TMPDIR`), so pipelines are compiled once.
- Presentation through Android's gralloc and hardware buffers shared with other apps, including
  MediaTek's AFBC-compressed ones (see [Gralloc](#gralloc)).
- `VK_EXT_map_memory_placed` for whole allocations on kbase. Placed subranges are not enabled
  (`memoryMapRangePlaced=false`).

Not done yet: sparse resources (kbase cannot remap GPU pages, so Direct3D 12 stops at feature level
11_1), and mesh shaders (no Bifrost or Valhall GPU has them in hardware).

On phones with 4 GB of RAM or less, give Minecraft about 600 MB of Java heap: GPU memory comes out
of the same RAM, and with a 1 GB heap the system kills the game while it loads a world.

## Gralloc

To present, and to import buffers from other apps, the driver has to know how each buffer is laid
out. It asks the device's gralloc HAL through libui's `GraphicBufferMapper` (any mapper from
IMapper 2.0 to IMapper 5), and otherwise reads Arm's and MediaTek's buffer handles directly.

The Android build uses Mesa's `android-stub` headers and API 29 NDK toolchain. On kbase, ordinary
allocations use kbase memory; host-visible allocations use dma-heap/ION dma-bufs when available,
with an Android HardwareBuffer/gralloc dma-buf fallback. Placed maps alias those dma-buf pages at
the requested address. This fallback and the device's gralloc behavior still require target-device
validation.

## Requirements

Tools:

| Tool | Version | Notes |
|---|---|---|
| Linux or WSL | | the host tools need LLVM |
| Android NDK | r27d (`27.3.13750724`) | pinned; API 29 aarch64 compiler and `llvm-strip` |
| Meson | 1.4.0 or newer | |
| Ninja | any recent | |
| Python | 3.10 or newer | with `mako`, `packaging` and `pyyaml` |
| glslangValidator | 12.2 or newer | from the Vulkan SDK or your distribution |
| LLVM, clang, libclc, SPIR-V LLVM translator | one major version, 21 tested | for the host tools |

On Ubuntu:

```sh
sudo apt install meson ninja-build glslang-tools pkg-config python3-mako python3-packaging \
    python3-yaml llvm-21-dev libclang-21-dev clang-21 libclc-21-dev libllvmspirvlib-21-dev \
    libxcb1-dev libxcb-randr0-dev libxcb-dri3-dev libxcb-present-dev libxcb-shm0-dev \
    libxcb-sync-dev libxcb-xfixes0-dev libx11-dev libx11-xcb-dev libxshmfence-dev
```

Dependencies are fetched by Meson on the first configure, so that step needs network access:
The X11/XCB development packages supply headers and pkg-config metadata only; the Android driver
loads those libraries dynamically at runtime for its optional X11 WSI.

| Library | Version | Use |
|---|---|---|
| libdrm | 2.4.133 | linked statically |
| zlib | 1.3.1 | linked statically |
| Expat | 2.5.0 | required by the configure step, not linked into the driver |

## Building

```sh
./build.sh /path/to/android-ndk-r27d
```

The NDK path can also come from `ANDROID_NDK_HOME` or `ANDROID_NDK_ROOT`. The script fetches the
pinned Mesa commit and zenithblue rc4 sources, applies the `g615-v11-csf` universal profile, then
cross-builds for aarch64 Android API 29 with Meson. That profile includes the v9 JM backend alongside
the CSF and Bifrost paths. The working sources and build files are cached under `build-rc4/` (set
`BUILD_DIR` to change it); `UPSTREAM_DIR` and `MESA_DIR` can point at existing checkouts.

The resulting `.adpkg.zip` contains `meta.json`, `libvulkan_panfrost.so`, and `LICENSES.txt`.
License and third-party notice texts are kept outside the metadata so driver importers with
metadata-size limits can read `meta.json`. The 49 additional downstream patches described for
this build were not supplied as patch files and are not applied.

## Runtime switches

| Environment | Effect |
|---|---|
| `PANVK_DEBUG=startup` | logs why the device could not be created |
| `PANVK_FORCE_IDVS=1` | turns index-driven vertex shading back on (off by default on Bifrost) |
| `PANVK_NO_MEDIUMP=1` | compiles `mediump` shader code at 32 bits |
| `MESA_SHADER_CACHE_DISABLE=true` | turns the disk shader cache off |
| `MESA_LOG_FILE=/path` | writes Mesa diagnostics to the specified file |
| `MESA_LOG_FILE_AUTO=1` | writes Mesa diagnostics to a generated temporary file |

On Android, the rc4 build also writes Mesa diagnostics by default to
`Download/logdriverszyq/mesa_log_<app>_<time>.txt` and Android logcat. If
`Download` is not writable, logcat remains available. The periodic GPU memory
reporter in the checked-in source snapshot is not yet included in the rc4 build.

## Disclaimer

This project was developed with heavy use of AI tools. This Ziqu build has not been tested on a
physical device; upstream test reports do not establish compatibility with this build or the
Dimensity 6300.

## License

Project-specific changes are MIT licensed (`LICENSE`). Mesa files and the applied patch-stack
changes retain their per-file licenses. `THIRD_PARTY_NOTICES.md`, Mesa's `licenses/`, and
`LICENSES/` document the attributions and license texts. Android stub headers are Apache-2.0
(The Android Open Source Project). The package includes notices and license texts.

This project is not affiliated with or endorsed by Arm, Samsung, MediaTek, Google or the Mesa
project. Arm, Mali and Immortalis are trademarks of Arm Limited. Samsung, Galaxy and Exynos are
trademarks of Samsung Electronics. MediaTek, Helio and Dimensity are trademarks of MediaTek Inc.
Android is a trademark of Google LLC.
