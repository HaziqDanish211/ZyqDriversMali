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
    <a href="#jm-lifecycle-audit">JM lifecycle audit</a> ·
    <a href="#build">Build</a> ·
    <a href="#zyqdiagnostics">ZyqDiagnostics</a> ·
    <a href="#related-apps">Related apps</a> ·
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

<a id="jm-lifecycle-audit"></a>

## JM lifecycle audit

The rebased JM 001 patch is an isolated **audit candidate**, not part of the
selected patch series. Its rebase against Mesa `5a07217` is verified, but the
patch is not accepted. No build or compilation has been run for this candidate.
The detailed state-transition design and provenance are in
[`driver/zyqmali-drivers/provenance.json`](driver/zyqmali-drivers/provenance.json).

Four safety gates remain:

| Question | Current evidence and decision |
|---|---|
| Exactly one terminal event per atom? | **Not proven for the target kernel.** The public Kbase UAPI has event-suppression modes, so an event cannot be assumed for every successful atom. The examined [Arm Bifrost event handler](https://github.com/TinkerBoard/debian_kernel/blob/8bb796b3eff3bc0fcc89406f9f83fd9a224b7526/drivers/gpu/arm/bifrost_for_linux/mali_kbase_event.c) reports normal events, but this older public source is not the device's MediaTek Kbase 11.38 source. |
| When may an 8-bit atom ID be reused? | Reuse only after the matching completion has been consumed and the kernel contract rules out any later event for that submission. Generation tokens do not distinguish a late duplicate event. If that guarantee cannot be verified, **quarantine the ID for the lifetime of the context**; do not recycle it. Event-suppression flags must not be used for tracked atoms unless another completion proof exists. |
| How is probe ID 255 isolated? | Reserve 255 exclusively for the startup probe and never allocate it to runtime work. Keep it reserved if the probe times out; a late probe event must remain identifiable and must not be attached to a runtime atom. The existing candidate has not yet been changed to implement this policy. |
| What proves teardown is quiesced? | The examined public kernel source closes a context through `kbase_destroy_context()` and context-zap/zero-job handling; its JM wait path can reset the GPU after a timeout and wait for reset completion ([JM source](https://github.com/TinkerBoard/debian_kernel/blob/8bb796b3eff3bc0fcc89406f9f83fd9a224b7526)). This is useful source evidence, **not proof for the target kernel or current PanVK teardown order**. PanVK currently releases device resources before closing its kbase fd, so the close-time barrier alone does not establish safety. |

Until target-kernel behavior and resource teardown ordering are verified, JM 001
remains blocked. Test9 and the main patch series are not part of this audit.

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
| `logs/` | Destination for emulator logs exported by a host emulator app |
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
| [zenithblue-oss / panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android) | A separate Android kbase PanVK project with a universal v6-v14 driver, including a v9 JM profile, build/validation tooling, and PanProbe. Its [PanProbe 1.3.2 results](https://github.com/zenithblue-oss/panvk-kbase-android/blob/cf70e02b918e1864cbcd746a7fefa57b96c673ce/docs/releases/panprobe-1.3.2.md) report 41/41 tests and 0 `DEVICE_LOST` on a Lenovo TB336FU Mali-G57 using their build 122i. This is useful comparative evidence, not validation of our distinct Mesa build or package. |

The Noysz project's published device and CTS results describe its own source
and binaries; they do **not** validate a fresh build from this repository.
More attribution and licensing details are in
[`driver/THIRD_PARTY_NOTICES.md`](driver/THIRD_PARTY_NOTICES.md).

<a id="related-apps"></a>

## Related apps and potential test targets

These projects are useful references for Mali Vulkan compatibility testing,
but none is currently integrated with ZyqDriversMali:

| Project | What it is | Relevance and status |
|---|---|---|
| [Eden](https://git.eden-emu.dev/eden-emu/eden) | Nintendo Switch emulator for Android and other platforms. | One possible test target. The attached log reports missing Vulkan features and limits; it does not confirm that PanVK was loaded. |
| [Lemon](https://github.com/Ghael-V/Lemon-Project) | Android-only Nintendo Switch emulator derived from the yuzu/Eden line. | Its README says Mali support was added in v1.1 and lists experimental PanVK downloads for Mali-G615, G720 and G52. Its Android native code also permits custom-driver loading on Mali; G57 and this package remain unverified. |
| [Peanuts Native](https://github.com/igawa6/peanuts-native) | Android app that runs supported ARM64 game code natively and translates graphics through Vulkan; its project describes itself as **not an emulator**. | A possible separate application for future PanVK compatibility testing. No PanVK support is claimed here. |
| [MaliPeanutGPT / peanuts-native-mali](https://github.com/Elphari97/peanuts-native-mali) | Experimental Peanuts Native fork focused on stock Vulkan drivers on ARM Mali GPUs. | Its README reports testing on Mali-G925; Mali-G57 and use with this custom PanVK package remain unverified. |

### Eden log case study

The attached Eden log reports Vulkan API `1.4.343`, then reports that the
queried device lacks `VK_EXT_vertex_attribute_divisor`, several required
features, and required limits (`maxViewports` is 1; Eden requires at least 16,
and `maxClipDistances` is 0; Eden requires at least 8). Eden's
`GetSuitability()` marks the device unsuitable, but the device constructor
logs that it will continue anyway. These messages identify a capability
mismatch; by themselves, they do not prove the final game-crash cause.

This package is built against Vulkan API `1.3.363`. The log's API `1.4.343`
therefore strongly suggests Eden queried the Android system Vulkan driver
instead of this PanVK package, though the log alone is not definitive. First
verify that Eden installed and selected the custom package and that its
Vulkan loader actually loaded `libvulkan_panfrost.so`. Check Android logcat
for `Mesa driver log file:` and `ZyqDiagnostics memory report:`; the latter
is emitted when PanVK creates a device. If PanVK is confirmed loaded and the
same capability errors remain, the missing capabilities need real driver
implementation or a properly supported emulator fallback. Do not bypass
Eden's checks or advertise unsupported Vulkan features as a workaround.

The `logs/` folder is a shared destination, not a universal Android log
collector. PanVK cannot read another app's private log files. Each emulator
must export its own log through an app-side integration; Android may also
block writes to the shared-storage root, in which case use the app-specific
fallback or an explicit Android document/media API.

Eden's current Android custom-driver gate checks for Qualcomm's KGSL device
node, preventing selection on Mali. Lemon's
[Android native code](https://github.com/Ghael-V/Lemon-Project/blob/92e2c6ad2a359121dd09411cc8e21ec1fa7a4eab/src/android/app/src/main/jni/native.cpp)
shows the small emulator-side difference: accept `/dev/mali0` as well as
`/dev/kgsl-3d0` on supported Android versions. Its code comments explain that
the adrenotools custom path swaps the Vulkan HAL and is not inherently
Adreno-only; KGSL-specific helpers remain Adreno-specific. Our PanVK build
exports Android's `HMI` HAL module symbol and the direct
`vkGetInstanceProcAddr` entrypoint, so the custom-driver eligibility gate is
the likely blocker—not a reason to fake Vulkan features. Changing that gate
would expose driver selection, but actual loading and Eden's separate Vulkan
feature/limit requirements still need device testing.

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
