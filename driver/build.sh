#!/bin/sh
# Build the universal Android PanVK driver from the pinned Mesa and kbase sources.
#
# usage: ./build.sh [path-to-android-ndk-r27d]
#   The NDK can also come from ANDROID_NDK_HOME or ANDROID_NDK_ROOT.
#   BUILD_DIR overrides the local build directory (default: build-rc4).
#   UPSTREAM_DIR overrides the cached zenithblue source checkout.
set -eu

cd "$(dirname "$0")"
ROOT=$(pwd)

MESA_COMMIT=5a07217f034b3e50d8c7c7794f97a2df1742613b
MESA_REPO=https://gitlab.freedesktop.org/mesa/mesa.git
KBASE_REPO=https://github.com/zenithblue-oss/panvk-kbase-android.git
KBASE_TAG=panvk-kbase-v0.1.0-rc4
KBASE_COMMIT=5b87b74d3e2580d5816e7f2c629f6f016a462f28
PROFILE=g615-v11-csf
ANDROID_API_LEVEL=29
NDK_REVISION=27.3.13750724

NDK="${1:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
if [ -z "$NDK" ] || [ ! -f "$NDK/source.properties" ]; then
   echo "error: pass the Android NDK r27d path or set ANDROID_NDK_HOME" >&2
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

BUILD="${BUILD_DIR:-build-rc4}"
UPSTREAM="${UPSTREAM_DIR:-$BUILD/upstream}"
NDK_BIN="$NDK/toolchains/llvm/prebuilt/$HOST/bin"
if [ ! -x "$NDK_BIN/aarch64-linux-android${ANDROID_API_LEVEL}-clang" ]; then
   echo "error: no API $ANDROID_API_LEVEL arm64 compiler in $NDK_BIN" >&2
   exit 1
fi

mkdir -p "$BUILD"
if [ ! -d "$UPSTREAM/.git" ]; then
   if [ -e "$UPSTREAM" ]; then
      echo "error: $UPSTREAM exists but is not the pinned upstream checkout" >&2
      exit 1
   fi
   git clone --filter=blob:none --no-checkout "$KBASE_REPO" "$UPSTREAM"
fi

ORIGIN=$(git -C "$UPSTREAM" remote get-url origin)
case "$ORIGIN" in
   "$KBASE_REPO"|"${KBASE_REPO%.git}") ;;
   *) echo "error: unexpected upstream origin: $ORIGIN" >&2; exit 1 ;;
esac

git -C "$UPSTREAM" sparse-checkout set scripts patches profiles meson
git -C "$UPSTREAM" fetch --depth 1 origin "$KBASE_COMMIT"
git -C "$UPSTREAM" checkout --detach "$KBASE_COMMIT"
if [ "$(git -C "$UPSTREAM" rev-parse HEAD)" != "$KBASE_COMMIT" ]; then
   echo "error: upstream checkout does not match $KBASE_TAG" >&2
   exit 1
fi
if ! grep -Fq "\"mesaCommit\": \"$MESA_COMMIT\"" "$UPSTREAM/sources.lock"; then
   echo "error: upstream sources.lock does not pin the requested Mesa commit" >&2
   exit 1
fi
ANDROID_BUILD_PATCH="$ROOT/android/build-android-cross-deps.patch"
if ! git -C "$UPSTREAM" apply --reverse --check "$ANDROID_BUILD_PATCH" >/dev/null 2>&1; then
   git -C "$UPSTREAM" apply --check "$ANDROID_BUILD_PATCH"
   git -C "$UPSTREAM" apply "$ANDROID_BUILD_PATCH"
fi
mkdir -p "$UPSTREAM/work/android-deps/lib/pkgconfig"

MESA="${MESA_DIR:-$BUILD/mesa}"
PATH="$NDK_BIN:$PATH"
export PATH
export MESA_GIT_SHA1_OVERRIDE="$MESA_COMMIT"

if [ ! -d "$MESA/.git" ]; then
   if [ -e "$MESA" ]; then
      echo "error: $MESA exists but is not a Mesa checkout" >&2
      exit 1
   fi
   git clone --filter=blob:none --no-checkout --depth 1 "$MESA_REPO" "$MESA"
fi

ORIGIN=$(git -C "$MESA" remote get-url origin)
case "$ORIGIN" in
   "$MESA_REPO"|"${MESA_REPO%.git}") ;;
   *) echo "error: unexpected Mesa origin: $ORIGIN" >&2; exit 1 ;;
esac
git -C "$MESA" sparse-checkout set src include subprojects meson bin android
git -C "$MESA" fetch --depth 1 origin "$MESA_COMMIT"
git -C "$MESA" checkout --detach "$MESA_COMMIT"
git -C "$MESA" reset --hard "$MESA_COMMIT"
git -C "$MESA" clean -fdq -- src include subprojects meson bin android
"$UPSTREAM/scripts/apply-patches.sh" --profile "$PROFILE" --mesa "$MESA"
if [ "$(git -C "$MESA" rev-parse HEAD)" != "$MESA_COMMIT" ]; then
   echo "error: fetched Mesa source does not match the requested commit" >&2
   exit 1
fi
python3 "$ROOT/android/apply-android-logging.py" "$MESA"
MESA="$MESA" "$UPSTREAM/scripts/build-android.sh" \
   --profile "$PROFILE" --api "$ANDROID_API_LEVEL" --ndk "$NDK"

SOURCE_SO="$UPSTREAM/dist/android-$PROFILE/libvulkan_panfrost.so"
STRIPPED_SO="$BUILD/libvulkan_panfrost.so"
if [ ! -f "$SOURCE_SO" ]; then
   echo "error: Android build did not produce $SOURCE_SO" >&2
   exit 1
fi
"$NDK_BIN/llvm-strip" -o "$STRIPPED_SO" "$SOURCE_SO"

PATCH_SERIES_ID=$(python3 "$UPSTREAM/scripts/compute-patch-series-id.py" --profile "$PROFILE")
MESA_SOURCE_COMMIT="$MESA_COMMIT" \
KBASE_PATCH_TAG="$KBASE_TAG" \
KBASE_PATCH_COMMIT="$KBASE_COMMIT" \
PATCH_SERIES_ID="$PATCH_SERIES_ID" \
KBASE_PROFILE="$PROFILE" \
ANDROID_NDK_REVISION="$NDK_REVISION" \
ANDROID_API_LEVEL="$ANDROID_API_LEVEL" \
python3 android/package.py "$STRIPPED_SO" dist
