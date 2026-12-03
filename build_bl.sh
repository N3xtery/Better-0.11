#!/bin/bash
set -e
apk="Better_0.11-BL_addon-1.2.1.apk"
export JAVA_HOME=/usr/lib/jvm/temurin-8-jdk-amd64/
export PATH="$JAVA_HOME/bin:$PATH"
$ANDROID_NDK_HOME/ndk-build "APP_ABI=armeabi-v7a"
ant release
jarsigner -verbose -sigalg SHA1withRSA -digestalg SHA1 -keystore ./bin/my-release-key.jks -storepass "mcpebetter011" "./bin/Better 0.11-release-unsigned.apk" better011
rm -f "./bin/$apk"
../AndroidBuilding/build-tools/24.0.3/zipalign -v 4 "./bin/Better 0.11-release-unsigned.apk" "./bin/$apk"
rm -f "./bin/Better 0.11-release-unsigned.apk"
adb install --bypass-low-target-sdk-block "./bin/$apk"
