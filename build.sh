#!/system/bin/sh
# Build the GrowLike game APK on this phone: clang++ C++ -> .so,
# aapt2 + javac + d8 for the Java shell, then sign.  Usage:  sh build.sh
set -eu

cd "$(dirname "$0")"
MIN_SDK=${MIN_SDK:-26}
TARGET_SDK=${TARGET_SDK:-35}
VERSION_CODE=${VERSION_CODE:-1}
VERSION_NAME=${VERSION_NAME:-1.0}
KEYSTORE=${KEYSTORE:-$HOME/.android/debug.keystore}
KS_ALIAS=${KS_ALIAS:-androiddebugkey}
KS_PASS=${KS_PASS:-android}
export KS_PASS

fail() { echo "build: $*" >&2; exit 1; }
need() { command -v "$1" >/dev/null 2>&1 || fail "$1 is not installed."; }
[ -n "${PREFIX:-}" ] || fail "PREFIX is not set (run inside AndroidHarness)."
[ -f "$PREFIX/lib/libc++_shared.so" ] || fail "libc++_shared.so not found under \$PREFIX/lib."
[ -f /system/lib64/liblog.so ] || fail "/system/lib64/liblog.so not found (building on an Android device is expected)."

for tool in aapt2 javac jar d8 apksigner keytool clang++ python3; do need "$tool"; done
LLD="$PREFIX/bin/ld.lld"
[ -x "$LLD" ] || LLD=$(command -v ld.lld || true)
[ -n "$LLD" ] && [ -x "$LLD" ] || fail "ld.lld not found."

CLANG_VER=$(clang++ --version | sed -n 's/.*clang version \([0-9][0-9]*\).*/\1/p' | head -n 1)
CLANG_RES="$PREFIX/lib/clang/$CLANG_VER"
[ -d "$CLANG_RES" ] || fail "clang resource dir $CLANG_RES not found."

if [ -z "${ANDROID_JAR:-}" ]; then
    ANDROID_JAR=$(ls -d "$HOME"/android-sdk/platforms/android-*/android.jar 2>/dev/null | sort | tail -n 1 || true)
fi
[ -n "${ANDROID_JAR:-}" ] && [ -f "$ANDROID_JAR" ] || fail "android.jar not found. Run android_sdk_install, or set ANDROID_JAR."

PACKAGE=$(sed -n 's/.*package="\([^"]*\)".*/\1/p' AndroidManifest.xml | head -n 1)
[ -n "$PACKAGE" ] || fail "AndroidManifest.xml has no package attribute"

rm -rf build
mkdir -p build/classes build/dex build/gen build/native/lib/arm64-v8a

# ---- 1. Native C++ -> lib/arm64-v8a/libgrowlike.so ------------------------
echo "build: compiling cpp/game.cpp + cpp/jni.cpp (C++17, arm64-v8a)"
for src in cpp/game.cpp cpp/jni.cpp; do
    obj="build/native/$(basename "$src" .cpp).o"
    clang++ -O2 -std=c++17 -fPIC \
        -I"$PREFIX/include/c++/v1" \
        -I"$PREFIX/include/aarch64-linux-android" \
        -I"$PREFIX/include" \
        -resource-dir "$CLANG_RES" \
        -c "$src" -o "$obj"
done

echo "build: linking libgrowlike.so"
"$LLD" -shared -soname libgrowlike.so \
    -o build/native/lib/arm64-v8a/libgrowlike.so \
    build/native/game.o build/native/jni.o \
    -L"$PREFIX/lib" -lc++_shared \
    -L/system/lib64 -lc -lm -ldl -llog \
    --gc-sections
# The C++ standard library ships inside the APK, like an NDK shared-stdlib build.
cp "$PREFIX/lib/libc++_shared.so" build/native/lib/arm64-v8a/libc++_shared.so

# ---- 2. Resources + manifest ----------------------------------------------
LINK_INPUTS=""
if [ -d res ] && [ -n "$(ls -A res 2>/dev/null)" ]; then
    aapt2 compile --dir res -o build/res.zip
    LINK_INPUTS="build/res.zip"
fi
aapt2 link -I "$ANDROID_JAR" --manifest AndroidManifest.xml \
    --java build/gen --min-sdk-version "$MIN_SDK" --target-sdk-version "$TARGET_SDK" \
    --version-code "$VERSION_CODE" --version-name "$VERSION_NAME" \
    -o build/resources.apk $LINK_INPUTS

# ---- 3. Java compilation ---------------------------------------------------
echo "build: compiling Java"
find src build/gen -name '*.java' > build/sources.list
javac -encoding UTF-8 -source 1.8 -target 1.8 \
    -bootclasspath "$ANDROID_JAR" \
    -d build/classes @build/sources.list

# ---- 4. DEX + APK assembly ------------------------------------------------
echo "build: d8 -> classes.dex"
find build/classes -name '*.class' > build/classfiles.list
d8 --min-api "$MIN_SDK" --output build/dex --lib "$ANDROID_JAR" @build/classfiles.list

# Assemble unsigned APK
python3 - <<'PYEOF'
import zipfile, struct, os, sys

ALIGN = 4
zf = zipfile.ZipFile("build/unsigned.apk", "w", compression=zipfile.ZIP_DEFLATED)

# resources.arsc must be uncompressed and 4-byte aligned
def add_aligned(zf, src, arc, align=ALIGN):
    with open(src, "rb") as f:
        blob = f.read()
    # calculate padding to align next local header
    # header size = 30 + len(name) + extra_len
    name = arc.encode()
    extra = struct.pack("<HHI", 0xD935, 4, align)  # zipalign extra field
    header = 30 + len(name) + 4 + len(extra)
    pad = (-header) % align
    info = zipfile.ZipInfo(arc)
    info.compress_type = zipfile.ZIP_STORED
    info.external_attr = 0o644 << 16
    info.extra = extra + b"\x00" * pad
    zf.writestr(info, blob)

# Add resources.apk content (resources.arsc, res/, META-INF/)
with zipfile.ZipFile("build/resources.apk", "r") as rf:
    for info in rf.infolist():
        if info.compress_type == zipfile.ZIP_STORED:
            info.extra = info.extra or b""
        zf.writestr(info, rf.read(info))

# Add native libs
for lib in ("libgrowlike.so", "libc++_shared.so"):
    src = f"build/native/lib/arm64-v8a/{lib}"
    arc = f"lib/arm64-v8a/{lib}"
    add_aligned(zf, src, arc)

# classes.dex
add_aligned(zf, "build/dex/classes.dex", "classes.dex")

zf.close()
PYEOF

# ---- 5. Sign --------------------------------------------------------------
if [ ! -f "$KEYSTORE" ]; then
    mkdir -p "$(dirname "$KEYSTORE")"
    keytool -genkeypair -keystore "$KEYSTORE" -storepass "$KS_PASS" -keypass "$KS_PASS" \
        -alias "$KS_ALIAS" -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Android Debug,O=Android,C=US"
fi

OUT="build/$PACKAGE.apk"
apksigner sign --ks "$KEYSTORE" --ks-key-alias "$KS_ALIAS" \
    --ks-pass env:KS_PASS --key-pass env:KS_PASS --out "$OUT" build/unsigned.apk
apksigner verify "$OUT"

echo "APK: $(pwd)/$OUT"
echo "Package: $PACKAGE"
