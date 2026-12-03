<h1 align="center">ZyqDriversMali</h1>

<p align="center">
  Experimental Android PanVK work for Mali-G57
  <br>
  <kbd>G57 / VALHALL V9 / JOB MANAGER</kbd>
</p>

<p align="center">
  <strong>PACKAGE BUILT</strong> &nbsp;|&nbsp;
  <strong>DEVICE TEST PENDING</strong> &nbsp;|&nbsp;
  <strong>EXPERIMENTAL</strong>
</p>

---

> [!CAUTION]
> A successful compile and package do not prove that the driver loads or that
> games run safely. This build has **not** been tested on a Mali-G57 Android
> device. An Android emulator may not expose Mali-G57 hardware or the kbase
> interface this driver requires.

## At a glance

| | |
|---|---|
| **GPU target** | Mali-G57, Valhall v9 JM |
| **Mesa base** | JimVulkan `26.3.0-devel`, pinned commit `fb3b49d016544c19d83e558462f2d29470e77c28` |
| **Android build** | API 29, NDK r27d (`27.3.13750724`) |
| **Build result** | ARM64 `libvulkan_panfrost.so` compiles and links |
| **Package** | [Download alpha10](https://github.com/HaziqDanish211/ZyqDriversMali/releases/download/v0.1.0-alpha10/mali-panvk-g57-jm-26.3.0-devel.adpkg.zip) |
| **Device test** | Not performed |

The source keeps Mesa's Bifrost and CSF paths, but this project currently ports
only the G57 v9 job-manager path. The other GPU families are not claimed as
supported or tested.

## Build

Install the prerequisites listed in [`driver/README.md`](driver/README.md), then
run:

```sh
cd driver
./build.sh "$ANDROID_NDK_HOME"
```

The script pins the source revision, applies the local
[G57 v9 patch](driver/patches/jimvulkan-g57-v9.patch), builds the driver, and
creates an `.adpkg.zip` package. By default, the shared library is written to:

```text
driver/build-jimvulkan-g57/build-android/src/panfrost/vulkan/libvulkan_panfrost.so
```

The package is written to
[`driver/dist/mali-panvk-g57-jm-26.3.0-devel.adpkg.zip`](driver/dist/mali-panvk-g57-jm-26.3.0-devel.adpkg.zip)
and attached to the [alpha10 release](https://github.com/HaziqDanish211/ZyqDriversMali/releases/tag/v0.1.0-alpha10).
It is for cautious testing through a custom driver loader, not a system-driver
replacement. Runtime behavior remains unverified.

Package SHA-256:
`c9fa7c2fdd811f134151d8cfb847b402dbfdc89f142bf3dc5e2350856952c3e7`.

## Status

| Area | Current status |
|---|---|
| G57 v9 JM | Android API 29 compile, link, and package pass; runtime remains untested |
| Android Mesa logs | Written to `Download/logdriverszyq/mesa_log_<app>_<time>.txt`, with logcat fallback |
| GPU memory reporter | Not included in this build |
| Integer texel, tessellation, stale data, BC decode, G57 barriers, present crash | Not independently verified on this port |
| Vulkan conformance and game stability | Not tested |

## Source and notices

The build uses the pinned JimVulkan/Mesa source and this repository's G57 port
patch. Mesa-derived files retain their upstream license and copyright notices;
see [`driver/THIRD_PARTY_NOTICES.md`](driver/THIRD_PARTY_NOTICES.md) and
[`driver/LICENSE`](driver/LICENSE).
