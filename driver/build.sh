#!/bin/sh
# Build the experimental Mali-G57 JM driver from pinned upstream Mesa sources.
#
# usage: ./build.sh [path-to-android-ndk-r27d]
# The NDK can also come from ANDROID_NDK_HOME or ANDROID_NDK_ROOT.
# BUILD_DIR overrides the build and source cache (default: build-zyq-g57-alpha-0.1.0).
# MESA_DIR can point at a clean checkout of the pinned upstream Mesa commit.
set -eu

cd "$(dirname "$0")"
ROOT=$(pwd)

MESA_REPO=https://gitlab.freedesktop.org/mesa/mesa.git
MESA_COMMIT=feeadb5f55f4ba14a5c5ddc84ba20177e419cffb
PATCH_STACK_SOURCE_COMMIT=7f28e47db6e50215fbe2935cecaf048f23d6dbfb
PATCH_STACK_ID=zyq-g57-alpha-0.1.0
ANDROID_API_LEVEL=29
NDK_REVISION=27.3.13750724
BUILD_JOBS="${BUILD_JOBS:-1}"
PATCH_DIR="$ROOT/patches/fourfectvk-test9"
PATCH_SERIES="$PATCH_DIR/series"
MESON_PACKAGE_CACHE_DIR="${MESON_PACKAGE_CACHE_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/meson-packagecache}"
mkdir -p "$MESON_PACKAGE_CACHE_DIR"
export MESON_PACKAGE_CACHE_DIR

NDK="${1:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
if [ -z "$NDK" ] || [ ! -f "$NDK/source.properties" ]; then
   echo "error: pass the Android NDK r27d path or set ANDROID_NDK_HOME" >&2
   exit 1
fi

case "$BUILD_JOBS" in
   ""|*[!0-9]*)
      echo "error: BUILD_JOBS must be a positive integer" >&2
      exit 1
      ;;
esac
if [ "$BUILD_JOBS" -lt 1 ]; then
   echo "error: BUILD_JOBS must be a positive integer" >&2
   exit 1
fi

ACTUAL_NDK_REVISION=$(sed -n 's/^Pkg.Revision = //p' "$NDK/source.properties")
if [ "$ACTUAL_NDK_REVISION" != "$NDK_REVISION" ]; then
   echo "error: expected Android NDK $NDK_REVISION, found $ACTUAL_NDK_REVISION" >&2
   exit 1
fi

case "$(uname -s)" in
   Linux*) HOST=linux-x86_64 ;;
   *) echo "error: build on Linux (or WSL)" >&2; exit 1 ;;
esac

for tool in git meson ninja python3 pkg-config glslangValidator; do
   if ! command -v "$tool" >/dev/null 2>&1; then
      echo "error: $tool not found in PATH" >&2
      exit 1
   fi
done

BUILD="${BUILD_DIR:-build-zyq-g57-alpha-0.1.0}"
case "$BUILD" in
   /*) ;;
   *) BUILD="$ROOT/$BUILD" ;;
esac
MESA="${MESA_DIR:-$BUILD/mesa}"
case "$MESA" in
   /*) ;;
   *) MESA="$ROOT/$MESA" ;;
esac

NDK_BIN="$NDK/toolchains/llvm/prebuilt/$HOST/bin"
if [ ! -x "$NDK_BIN/aarch64-linux-android${ANDROID_API_LEVEL}-clang" ]; then
   echo "error: no API $ANDROID_API_LEVEL arm64 compiler in $NDK_BIN" >&2
   exit 1
fi
if [ ! -f "$PATCH_SERIES" ]; then
   echo "error: pinned PanVK patch series not found: $PATCH_SERIES" >&2
   exit 1
fi

mkdir -p "$BUILD"
if ! git -C "$MESA" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
   if [ -e "$MESA" ]; then
      echo "error: $MESA exists but is not a Git checkout" >&2
      exit 1
   fi
   git clone --filter=blob:none --no-checkout "$MESA_REPO" "$MESA"
fi

ORIGIN=$(git -C "$MESA" remote get-url origin)
case "$ORIGIN" in
   "$MESA_REPO"|"${MESA_REPO%.git}") ;;
   *) echo "error: unexpected Mesa origin: $ORIGIN" >&2; exit 1 ;;
esac

git -C "$MESA" fetch --depth 1 origin "$MESA_COMMIT"
git -C "$MESA" checkout --detach "$MESA_COMMIT"
if [ "$(git -C "$MESA" rev-parse HEAD)" != "$MESA_COMMIT" ]; then
   echo "error: Mesa checkout does not match the pinned upstream commit" >&2
   exit 1
fi

PATCH_STACK_SHA256=$(python3 - "$PATCH_DIR" "$ROOT" "$PATCH_STACK_SOURCE_COMMIT" <<'PY'
import hashlib
from pathlib import Path
import sys

patch_root = Path(sys.argv[1])
project_root = Path(sys.argv[2])
source_commit = sys.argv[3]
series = patch_root / "series"
entries = [
    line.strip()
    for line in series.read_text().splitlines()
    if line.strip() and not line.lstrip().startswith("#")
]
if not entries:
    raise SystemExit("error: PanVK patch series is empty")

digest = hashlib.sha256()
digest.update(source_commit.encode())
digest.update(b"\0")
for relative_path in entries:
    path = patch_root / relative_path
    if not path.is_file():
        raise SystemExit(f"error: patch in series is missing: {relative_path}")
    digest.update(relative_path.encode())
    digest.update(b"\0")
    digest.update(path.read_bytes())
    digest.update(b"\0")
for relative_path in (
    "android/apply-android-logging.py",
    "src/util/u_android_app_dir.h",
):
    path = project_root / relative_path
    if not path.is_file():
        raise SystemExit(f"error: Android logging source is missing: {relative_path}")
    digest.update(relative_path.encode())
    digest.update(b"\0")
    digest.update(path.read_bytes())
    digest.update(b"\0")
print(digest.hexdigest())
PY
)

source_tree_hash()
(
   INDEX="$BUILD/.mesa-source-index.$$"
   rm -f "$INDEX" "$INDEX.lock"
   trap 'rm -f "$INDEX" "$INDEX.lock"' EXIT
   GIT_INDEX_FILE="$INDEX" git -C "$MESA" read-tree HEAD
   GIT_INDEX_FILE="$INDEX" git -C "$MESA" add -A
   GIT_INDEX_FILE="$INDEX" git -C "$MESA" write-tree
)

BASE_TREE=$(git -C "$MESA" rev-parse 'HEAD^{tree}')
MESA_TREE=$(source_tree_hash)
GIT_DIR=$(git -C "$MESA" rev-parse --absolute-git-dir)
SOURCE_STATE="$GIT_DIR/zyq-g57-alpha-0.1.0-source-state"
EXPECTED_STATE=$(printf '%s\n%s\n%s' "$MESA_COMMIT" "$PATCH_STACK_SHA256" "$MESA_TREE")

if [ "$MESA_TREE" = "$BASE_TREE" ]; then
   if [ -e "$SOURCE_STATE" ]; then
      echo "error: Mesa source state marker exists but the checkout is clean" >&2
      exit 1
   fi
   while IFS= read -r PATCH_REL || [ -n "$PATCH_REL" ]; do
      case "$PATCH_REL" in
         ""|\#*) continue ;;
      esac
      PATCH_FILE="$PATCH_DIR/$PATCH_REL"
      git -C "$MESA" apply --whitespace=fix --check "$PATCH_FILE"
      git -C "$MESA" apply --whitespace=fix "$PATCH_FILE"
      echo "Applied patch: $PATCH_REL"
   done < "$PATCH_SERIES"
   python3 "$ROOT/android/apply-android-logging.py" "$MESA"
   MESA_TREE=$(source_tree_hash)
   STATE_TMP="$SOURCE_STATE.tmp.$$"
   printf '%s\n%s\n%s\n' "$MESA_COMMIT" "$PATCH_STACK_SHA256" "$MESA_TREE" > "$STATE_TMP"
   mv "$STATE_TMP" "$SOURCE_STATE"
elif [ -f "$SOURCE_STATE" ] && [ "$(cat "$SOURCE_STATE")" = "$EXPECTED_STATE" ]; then
   echo "Verified existing Mesa source and ZyqDriversMali G57 Alpha core patch stack."
else
   echo "error: Mesa checkout is neither the clean pinned base nor the verified patched source" >&2
   echo "error: use a fresh MESA_DIR or investigate unexpected source changes" >&2
   exit 1
fi

BUILD_MANIFEST="$BUILD/source-manifest.txt"
{
   printf 'project=ZyqDriversMali\n'
   printf 'profile=g57-v9-jm\n'
   printf 'mesa_repository=%s\n' "$MESA_REPO"
   printf 'mesa_commit=%s\n' "$MESA_COMMIT"
   printf 'mesa_source_tree=%s\n' "$MESA_TREE"
   printf 'patch_stack_id=%s\n' "$PATCH_STACK_ID"
   printf 'patch_stack_source_commit=%s\n' "$PATCH_STACK_SOURCE_COMMIT"
   printf 'patch_stack_sha256=sha256:%s\n' "$PATCH_STACK_SHA256"
   printf 'android_ndk_revision=%s\n' "$NDK_REVISION"
   printf 'android_api_level=%s\n' "$ANDROID_API_LEVEL"
   printf 'build_jobs=%s\n' "$BUILD_JOBS"
   printf 'host_build_optimization=0\n'
   printf 'target_abi=arm64-v8a\n'
   printf 'meson_version=%s\n' "$(meson --version)"
   printf 'ninja_version=%s\n' "$(ninja --version)"
   printf 'clang_version=%s\n' "$("$NDK_BIN/aarch64-linux-android${ANDROID_API_LEVEL}-clang" --version | sed -n '1p')"
   printf 'glslang_version=%s\n' "$(glslangValidator --version | sed -n '1p')"
   printf 'core_patch_manifest:\n'
   while IFS= read -r PATCH_REL || [ -n "$PATCH_REL" ]; do
      case "$PATCH_REL" in ""|\#*) continue ;; esac
      printf '  %s  %s\n' "$(sha256sum "$PATCH_DIR/$PATCH_REL" | cut -d ' ' -f 1)" "$PATCH_REL"
   done < "$PATCH_SERIES"
   printf 'meson_options=vulkan-drivers:panfrost;panfrost-kmds:kbase;android-api:%s;android-platform\n' "$ANDROID_API_LEVEL"
} > "$BUILD_MANIFEST.tmp.$$"
mv "$BUILD_MANIFEST.tmp.$$" "$BUILD_MANIFEST"

PATH="$NDK_BIN:$PATH"
export PATH
export MESA_GIT_SHA1_OVERRIDE="$MESA_COMMIT"

HOSTB="$BUILD/build-host"
if [ ! -f "$HOSTB/build.ninja" ]; then
   meson setup "$HOSTB" "$MESA" \
      -Dbuildtype=custom -Doptimization=0 -Ddebug=false \
      -Dmesa-clc=enabled -Dprecomp-compiler=enabled \
      -Dvulkan-drivers=panfrost -Dpanfrost-kmds=kbase \
      -Dgallium-drivers= -Dplatforms= -Dllvm=enabled \
      -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
      -Dtools= -Dvideo-codecs= \
      -Dallow-fallback-for=libdrm --force-fallback-for=libdrm,expat,zlib \
      -Dlibdrm:default_library=static
else
   meson configure "$HOSTB" -Dbuildtype=custom -Doptimization=0 -Ddebug=false
fi
ninja -j "$BUILD_JOBS" -C "$HOSTB" src/compiler/clc/mesa_clc src/compiler/spirv/vtn_bindgen2 \
   src/panfrost/clc/panfrost_compile
mkdir -p "$HOSTB/bin"
cp "$HOSTB/src/compiler/clc/mesa_clc" "$HOSTB/src/compiler/spirv/vtn_bindgen2" \
   "$HOSTB/src/panfrost/clc/panfrost_compile" "$HOSTB/bin/"
PATH="$BUILD/build-host/bin:$PATH"
export PATH

ANDROIDB="$BUILD/build-android"
mkdir -p "$ANDROIDB" "$ANDROIDB/pkgconfig-empty"
cat > "$ANDROIDB/cross.ini" <<EOF
[binaries]
c = '$NDK_BIN/aarch64-linux-android${ANDROID_API_LEVEL}-clang'
cpp = '$NDK_BIN/aarch64-linux-android${ANDROID_API_LEVEL}-clang++'
ar = '$NDK_BIN/llvm-ar'
strip = '$NDK_BIN/llvm-strip'
pkg-config = 'pkg-config'

[properties]
pkg_config_libdir = ['$ANDROIDB/pkgconfig-empty']
cpp_link_args = ['-static-libstdc++']

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'
EOF

configure_android()
{
   meson setup "$@" --cross-file "$ANDROIDB/cross.ini" \
      -Dbuildtype=debugoptimized -Db_ndebug=true \
      -Dplatforms=android -Dplatform-sdk-version="$ANDROID_API_LEVEL" \
      -Dandroid-stub=true -Dandroid-strict=false -Dandroid-libbacktrace=disabled \
      -Dvulkan-drivers=panfrost -Dpanfrost-kmds=kbase \
      -Dgallium-drivers= -Dtools= -Dvideo-codecs= \
      -Dmesa-clc=system -Dprecomp-compiler=system \
      -Dllvm=disabled -Dzstd=disabled -Dlmsensors=disabled -Dperfetto=false \
      -Dglx=disabled -Dgbm=disabled -Degl=disabled -Dgles1=disabled -Dgles2=disabled \
      -Dallow-fallback-for=libdrm,perfetto --force-fallback-for=expat,libdrm,zlib \
      -Dlibdrm:default_library=static -Dexpat:default_library=static -Dzlib:default_library=static
}

if [ -f "$ANDROIDB/build.ninja" ]; then
   configure_android --reconfigure "$ANDROIDB" "$MESA"
else
   configure_android "$ANDROIDB" "$MESA"
fi

ninja -j "$BUILD_JOBS" -C "$ANDROIDB" src/panfrost/vulkan/libvulkan_panfrost.so

STRIPPED_SO="$BUILD/libvulkan_panfrost.so"
"$NDK_BIN/llvm-strip" -o "$STRIPPED_SO" \
   "$ANDROIDB/src/panfrost/vulkan/libvulkan_panfrost.so"
MESA_SOURCE_DIR="$MESA" \
MESA_SOURCE_COMMIT="$MESA_COMMIT" \
MESA_SOURCE_TREE="$MESA_TREE" \
PATCH_STACK_ID="$PATCH_STACK_ID" \
PATCH_STACK_SOURCE_COMMIT="$PATCH_STACK_SOURCE_COMMIT" \
PATCH_STACK_SHA256="sha256:$PATCH_STACK_SHA256" \
KBASE_PROFILE=g57-v9-jm \
ANDROID_NDK_REVISION="$NDK_REVISION" \
ANDROID_API_LEVEL="$ANDROID_API_LEVEL" \
PACKAGE_ID=zyqdriversmali-g57-0.1.0 \
python3 "$ROOT/android/package.py" "$STRIPPED_SO" "$ROOT/dist"

echo "Build and package complete."
