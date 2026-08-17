#!/bin/bash
set -e
export JAVA_HOME=/usr/lib/jvm/java-8-temurin-jdk/
export PATH="$JAVA_HOME/bin:$PATH"
$ANDROID_NDK_HOME/ndk-build "APP_ABI=armeabi-v7a"
ant debug -Dout.final.file=Better_0.11-BL_addon.apk
adb install --bypass-low-target-sdk-block "./bin/Better_0.11-BL_addon.apk"
