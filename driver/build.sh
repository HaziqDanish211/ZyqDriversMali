#!/bin/sh
# Build the experimental Mali-G57 JM driver from pinned JimVulkan Mesa sources.
#
# usage: ./build.sh [path-to-android-ndk-r27d]
# The NDK can also come from ANDROID_NDK_HOME or ANDROID_NDK_ROOT.
# BUILD_DIR overrides the build and source cache (default: build-jimvulkan-g57).
# MESA_DIR can point at an existing JimVulkan checkout.
set -eu

cd "$(dirname "$0")"
ROOT=$(pwd)

JIM_REPO=https://github.com/JimVulkan/mali-panvk.git
JIM_COMMIT=fb3b49d016544c19d83e558462f2d29470e77c28
ANDROID_API_LEVEL=29
NDK_REVISION=27.3.13750724
G57_PATCH="$ROOT/patches/jimvulkan-g57-v9.patch"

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

BUILD="${BUILD_DIR:-build-jimvulkan-g57}"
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
if [ ! -f "$G57_PATCH" ]; then
   echo "error: G57 source patch not found: $G57_PATCH" >&2
   exit 1
fi

mkdir -p "$BUILD"
if ! git -C "$MESA" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
   if [ -e "$MESA" ]; then
      echo "error: $MESA exists but is not a Git checkout" >&2
      exit 1
   fi
   git clone --filter=blob:none --no-checkout "$JIM_REPO" "$MESA"
fi

ORIGIN=$(git -C "$MESA" remote get-url origin)
case "$ORIGIN" in
   "$JIM_REPO"|"${JIM_REPO%.git}") ;;
   *) echo "error: unexpected Mesa origin: $ORIGIN" >&2; exit 1 ;;
esac

git -C "$MESA" fetch --depth 1 origin "$JIM_COMMIT"
git -C "$MESA" checkout --detach "$JIM_COMMIT"
if [ "$(git -C "$MESA" rev-parse HEAD)" != "$JIM_COMMIT" ]; then
   echo "error: JimVulkan checkout does not match the pinned commit" >&2
   exit 1
fi

if git -C "$MESA" apply --reverse --check "$G57_PATCH" >/dev/null 2>&1; then
   :
elif git -C "$MESA" apply --check "$G57_PATCH" >/dev/null 2>&1; then
   if [ -n "$(git -C "$MESA" status --porcelain)" ]; then
      echo "error: Mesa checkout has unexpected local changes" >&2
      exit 1
   fi
   git -C "$MESA" apply "$G57_PATCH"
else
   echo "error: G57 patch does not match the pinned JimVulkan source" >&2
   exit 1
fi

python3 "$ROOT/android/apply-android-logging.py" "$MESA"

PATH="$NDK_BIN:$PATH"
export PATH
export MESA_GIT_SHA1_OVERRIDE="$JIM_COMMIT"

HOSTB="$BUILD/build-host"
if [ ! -f "$HOSTB/build.ninja" ]; then
   meson setup "$HOSTB" "$MESA" \
      -Dbuildtype=debugoptimized \
      -Dmesa-clc=enabled -Dprecomp-compiler=enabled \
      -Dvulkan-drivers=panfrost -Dgallium-drivers= -Dplatforms= -Dllvm=enabled \
      -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
      -Dtools= -Dvideo-codecs= \
      -Dallow-fallback-for=libdrm --force-fallback-for=libdrm,expat,zlib \
      -Dlibdrm:default_library=static
fi
ninja -C "$HOSTB" src/compiler/clc/mesa_clc src/compiler/spirv/vtn_bindgen2 \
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
      -Dvulkan-drivers=panfrost -Dgallium-drivers= -Dtools= -Dvideo-codecs= \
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

ninja -C "$ANDROIDB" src/panfrost/vulkan/libvulkan_panfrost.so

STRIPPED_SO="$BUILD/libvulkan_panfrost.so"
"$NDK_BIN/llvm-strip" -o "$STRIPPED_SO" \
   "$ANDROIDB/src/panfrost/vulkan/libvulkan_panfrost.so"
PORT_PATCH_SHA256=$(python3 -c \
   'import hashlib, sys; print(hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest())' \
   "$G57_PATCH")
MESA_SOURCE_COMMIT="$JIM_COMMIT" \
G57_PORT_PATCH_SHA256="sha256:$PORT_PATCH_SHA256" \
KBASE_PROFILE=g57-v9-jm \
ANDROID_NDK_REVISION="$NDK_REVISION" \
ANDROID_API_LEVEL="$ANDROID_API_LEVEL" \
PACKAGE_ID=mali-panvk-g57-jm \
python3 "$ROOT/android/package.py" "$STRIPPED_SO" "$ROOT/dist"

echo "Build and package complete."
