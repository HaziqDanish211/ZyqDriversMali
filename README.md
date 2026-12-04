<div align="center">
  <h1>⚡ ZyqDriversMali</h1>
  <p><strong>PanVK experiments for Mali-G57</strong></p>
  <p>Valhall v9 · Android kbase · Job Manager</p>
  <p>
    <img alt="GPU Mali-G57" src="https://img.shields.io/badge/GPU-Mali--G57-42d392?style=for-the-badge">
    <img alt="Backend kbase JM" src="https://img.shields.io/badge/BACKEND-kbase%20JM-5686ff?style=for-the-badge">
    <img alt="Mesa 26.3.0-devel" src="https://img.shields.io/badge/MESA-26.3.0--devel-b66cff?style=for-the-badge">
    <img alt="Experimental" src="https://img.shields.io/badge/STATUS-EXPERIMENTAL-ffb454?style=for-the-badge">
  </p>
  <p>
    <a href="#project">Project</a> ·
    <a href="#build">Build</a> ·
    <a href="#zyqdiagnostics">ZyqDiagnostics</a> ·
    <a href="#source-credits">Source credits</a> ·
    <a href="#safety--status">Safety &amp; status</a>
  </p>
</div>

---

> [!IMPORTANT]
> This is an experimental driver project, not a ready-to-install replacement
> for your device's graphics driver. The Android arm64 build is compiled and
> packaged, but it has **not been tested on a Mali-G57 device**.

## Project

**ZyqDriversMali** explores a Vulkan **PanVK** path for **Mali-G57 (Valhall v9)**
through Android's proprietary **kbase Job Manager (JM)** interface.

<table>
  <tr>
    <td align="center"><strong>🎯 Target</strong><br>Mali-G57 · Valhall v9</td>
    <td align="center"><strong>⚙️ Backend</strong><br>Android kbase · JM</td>
    <td align="center"><strong>🧱 Foundation</strong><br>Mesa 26.3.0-devel</td>
    <td align="center"><strong>📱 Android</strong><br>API 29 · arm64</td>
  </tr>
</table>

The project is focused on a reproducible source and build path. A successful
build does not prove that the driver loads, renders correctly, or is stable on
real hardware.

## Build

See [`driver/README.md`](driver/README.md) for prerequisites and details.
With Android NDK r27d installed:

```sh
cd driver
./build.sh "$ANDROID_NDK_HOME"
```

The build pins official Mesa and applies the ordered community patch series in
[`driver/patches/fourfectvk-test9/series`](driver/patches/fourfectvk-test9/series).
The shared library and package are generated under `driver/build-panvk-g57-test9/`
and `driver/dist/`. The new `mali-panvk-g57-jm-26.3.0-devel.adpkg.zip` is built
from this source; the older Mesa 27 archive in `driver/dist/` predates the
migration and is **not** a build of the source described here.

The current package is also available in the
[v0.1.2 GitHub release](https://github.com/HaziqDanish211/ZyqDriversMali/releases/tag/v0.1.2).

<a id="zyqdiagnostics"></a>

## ZyqDiagnostics: Centralized Logging & GPU Memory Tracker

ZyqDiagnostics organizes driver logs under
`/storage/emulated/0/ZyqDriversLog/`:

| Folder | Purpose and status |
|---|---|
| `system/` | Active Mesa driver log output, also sent to Android logcat |
| `memory/` | PanVK GPU-memory tracker reports |
| `crashes/` | Reserved for future crash/startup-error reports; no crash handler is implemented yet |
| `display/` | Reserved for future display reports |

On Android the memory tracker starts automatically; set `PANVK_MEM_PROF=0`
to disable it. On non-Android builds, set `PANVK_MEM_PROF=1` to enable it.
The tracker first tries to create
`/storage/emulated/0/ZyqDriversLog/memory/panvk_memtrack_<package>_<timestamp>_<pid>.txt`,
then falls back to the app-specific
`Android/data/<package>/files/ZyqDriversLog/` directory, and finally the app's
private cache. Android's scoped-storage policy can block direct writes to
shared storage, so the report may be in one of these fallback locations.
The selected memory-report and system-log paths are printed to Android logcat
with the `MESA` tag.

The tracker records process-wide kbase allocation/free counts and cumulative
GPU virtual-address byte totals, current GPU virtual-address usage, known
initial backing, imported dma-buf objects whose backing is not measured,
failed allocations and the latest failure details, and process-lifetime peak
GPU VA. `VkDeviceMemory` is listed separately; Android process RAM is not
treated as GPU memory.

Samples are taken during active PanVK queue submissions, at most once every
two seconds, with a final sample on orderly device teardown. This is not a
background timer: idle periods may not be sampled. Ring-buffer history,
crash-triggered log flushing, and recovery of unfinished sessions on next
launch are not implemented. If Android cannot provide any writable report
location, the failure is logged and the tracker falls back to stderr. Eden and
the Driver Manager are not integrated with this feature.

To find the actual path while launching the driver, use:

```sh
adb logcat -v time -s MESA
```

Look for `Mesa driver log file:` and `ZyqDiagnostics memory report:`. If the
path is under `/sdcard/Android/data/<package>/files/`, it can be copied with
`adb pull` using that exact path. Shared storage access is not guaranteed
unless the host app grants the required permission.

Run `adb` commands from a computer with Android Platform Tools installed, not
inside the phone's `shell@...` prompt. From the phone shell itself, use
`logcat -v time -s MESA` without the `adb` prefix.

## Source credits

This work stands on Mesa and community PanVK research. Each repository below
has a different role in the current G57 JM effort:

| Source | Credit and role |
|---|---|
| [Mesa upstream](https://gitlab.freedesktop.org/mesa/mesa) | Official base: commit [`feeadb5f`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/feeadb5f55f4ba14a5c5ddc84ba20177e419cffb), `26.3.0-devel`. |
| [Noysz / panvk-g99-jm](https://github.com/Noysz/panvk-g99-jm) | Source of the selected public patch stack: commit [`7f28e47d`](https://github.com/Noysz/panvk-g99-jm/commit/7f28e47db6e50215fbe2935cecaf048f23d6dbfb). “Test9” is that project's snapshot name, not a ZyqDriversMali release. |
| [mexicanbr0auth / mesa-panvk-g57](https://github.com/mexicanbr0auth/mesa-panvk-g57) | G57 JM research reference. Its vertex-core requirement fix is represented in the selected stack; no separate source tree is layered on top. |
| [FristOneRR-Admin / FristOneRR-Panvk-Source](https://github.com/FristOneRR-Admin/FristOneRR-Panvk-Source) | Credited as related kbase PanVK work. Its documented focus is **CSF** GPUs such as Mali-G710/G925, so its implementation is not part of this **G57 JM** build. |

The Noysz project's published device and CTS results describe its own source
and binaries; they do **not** validate a fresh build from this repository.
More attribution and licensing details are in
[`driver/THIRD_PARTY_NOTICES.md`](driver/THIRD_PARTY_NOTICES.md).

## Safety & status

| Check | Status |
|---|---|
| Mesa + patch stack | Pinned; patch series applies to the pinned Mesa base |
| Migrated Android build | Mesa 26.3 built and packaged; ELF dependencies and ICD entrypoint audited |
| Mali-G57 device test | Not performed |
| Vulkan conformance, app compatibility, stability | Not established |
| System-driver replacement | Not supported |

Use only for cautious development/testing with a compatible custom driver
loader. Emulators may not expose Mali-G57 hardware or the required kbase
interface.

---

<div align="center">
  <sub>Maintained by <a href="https://github.com/HaziqDanish211">HaziqDanish211 (Zyq)</a> · Community research credited above · Experimental by design</sub>
</div>
