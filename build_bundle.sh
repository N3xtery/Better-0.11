#!/bin/bash
set -e

if [ "$1" == "x86" ]; then
    apk="PE-a0.11.2-1.2.1-x86.apk"
    unpacked="mcpe_unpacked_x86"
    arch="x86"
else
    apk="PE-a0.11.2-1.2.1-armv7.apk"
    unpacked="mcpe_unpacked"
    arch="armeabi-v7a"
fi

$ANDROID_NDK_HOME/ndk-build "APP_ABI=$arch"
mv "./libs/$arch/libcom.n3xtery.better011.so" "./bin/$unpacked/lib/$arch/libcom.n3xtery.better011.so"
java -jar ../AndroidBuilding/apktool.jar b "./bin/$unpacked" -o ./bin/temp_apk_unsigned.apk
jarsigner -verbose -sigalg SHA1withRSA -digestalg SHA1 -keystore ./bin/my-release-key.jks -storepass "mcpebetter011" ./bin/temp_apk_unsigned.apk better011
rm -f "./bin/$apk"
../AndroidBuilding/build-tools/24.0.3/zipalign -v 4 ./bin/temp_apk_unsigned.apk "./bin/$apk"
rm -f ./bin/temp_apk_unsigned.apk

if [ "$1" == "" ]; then
    adb install --bypass-low-target-sdk-block "./bin/$apk"
fi
