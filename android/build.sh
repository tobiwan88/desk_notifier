#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sdk=${ANDROID_HOME:-"$HOME/Library/Android/sdk"}
export JAVA_HOME=${JAVA_HOME:-"/Applications/Android Studio.app/Contents/jbr/Contents/Home"}
export PATH="$JAVA_HOME/bin:$sdk/build-tools/35.0.0:$PATH"
jar="$sdk/platforms/android-35/android.jar"
out=build
mkdir -p "$out" "$HOME/.android"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
aapt2 compile --dir res -o "$tmp/res.zip"
aapt2 link -A assets -I "$jar" --manifest AndroidManifest.xml -o "$tmp/app.apk" "$tmp/res.zip"
javac --release 11 -encoding UTF-8 -classpath "$jar" -d "$tmp/classes" src/*.java
d8 --min-api 26 --lib "$jar" --output "$tmp" "$tmp"/classes/de/desknotifier/*.class
(cd "$tmp" && zip -q app.apk classes.dex)
zipalign -f 4 "$tmp/app.apk" "$tmp/aligned.apk"
key="$HOME/.android/debug.keystore"
if [[ ! -f "$key" ]]; then
    keytool -genkeypair -keystore "$key" -storepass android -keypass android -alias androiddebugkey \
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug"
fi
apk="$out/DeskNotifier.apk"
apksigner sign --ks "$key" --ks-pass pass:android --ks-key-alias androiddebugkey --out "$apk" "$tmp/aligned.apk"
apksigner verify --verbose "$apk"
