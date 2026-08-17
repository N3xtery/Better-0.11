#!/bin/bash
set -e

gnustl_include="$ANDROID_NDK_HOME/sources/cxx-stl/gnu-libstdc++/4.9/include"
if [ "$1" == "arm" ]; then
    sysroot="$ANDROID_NDK_HOME/platforms/android-9/arch-arm"
    mod_compiler="$ANDROID_NDK_HOME/toolchains/arm-linux-androideabi-4.9/prebuilt/linux-x86_64/bin/arm-linux-androideabi-g++"
    strip_tool="$ANDROID_NDK_HOME/toolchains/arm-linux-androideabi-4.9/prebuilt/linux-x86_64/bin/arm-linux-androideabi-strip"
    gnustl_libs_include="$ANDROID_NDK_HOME/sources/cxx-stl/gnu-libstdc++/4.9/libs/armeabi-v7a/include"
    gnustl_lib="$ANDROID_NDK_HOME/sources/cxx-stl/gnu-libstdc++/4.9/libs/armeabi-v7a"
    minini_lib_dir="../libs/minIni/obj/local/armeabi-v7a"
    hook_lib_dir="../libs/HookZz/build/armeabi-v7a"
    hook_use="-lhookzz"
    binary="better011_arm.so"
else
    sysroot="$ANDROID_NDK_HOME/platforms/android-9/arch-x86"
    mod_compiler="$ANDROID_NDK_HOME/toolchains/x86-4.9/prebuilt/linux-x86_64/bin/i686-linux-android-g++"
    strip_tool="$ANDROID_NDK_HOME/toolchains/x86-4.9/prebuilt/linux-x86_64/bin/i686-linux-android-strip"
    gnustl_libs_include="$ANDROID_NDK_HOME/sources/cxx-stl/gnu-libstdc++/4.9/libs/x86/include"
    gnustl_lib="$ANDROID_NDK_HOME/sources/cxx-stl/gnu-libstdc++/4.9/libs/x86"
    minini_lib_dir="../libs/minIni/obj/local/x86"
    hook_lib_dir="../libs/subhook/build"
    hook_use="-lsubhook"
    binary="better011_x86.so"
fi

if [ "$2" == "release" ]; then
    configuration="-O2 -DNDEBUG"
else
    configuration=""
fi

$mod_compiler --sysroot="$sysroot" -I"$gnustl_include" -I"$gnustl_libs_include" -L"$gnustl_lib" -L"$hook_lib_dir" -L"$minini_lib_dir" \
        -shared -fPIC -static-libstdc++ -static-libgcc -std=gnu++11 -DNINECRAFT $configuration \
        -o "./bin/$binary" "./jni/main.cpp" "./jni/desc.cpp" "$hook_use" -lminini -lgnustl_static

$strip_tool --strip-debug "./bin/$binary"

if [ "$1" != "arm" ]; then
    mv ./bin/better011_x86.so ~/.nostalgialauncher/game/mods/
    cd ~/.nostalgialauncher/game
    ./ninecraft
fi
