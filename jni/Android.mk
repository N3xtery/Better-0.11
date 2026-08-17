LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_ARCH_ABI),x86)
include $(CLEAR_VARS)
LOCAL_MODULE := subhook
LOCAL_SRC_FILES := ../../libs/subhook/build/libsubhook.a
include $(PREBUILT_STATIC_LIBRARY)
else
include $(CLEAR_VARS)
LOCAL_MODULE := hookzz
LOCAL_SRC_FILES := ../../libs/HookZz/build/$(TARGET_ARCH_ABI)/libhookzz.a
include $(PREBUILT_STATIC_LIBRARY)
endif

include $(CLEAR_VARS)
LOCAL_MODULE := minini
LOCAL_SRC_FILES := ../../libs/minIni/obj/local/$(TARGET_ARCH_ABI)/libminini.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE    := com.n3xtery.better011
LOCAL_LDLIBS    := -L$(LOCAL_PATH) -ldl -llog -lstdc++
LOCAL_SRC_FILES :=                                   \
    main.cpp                                         \
    desc.cpp                                         \

ifeq ($(TARGET_ARCH_ABI),x86)
LOCAL_STATIC_LIBRARIES := subhook minini
else
LOCAL_STATIC_LIBRARIES := hookzz minini
endif

TARGET_NO_UNDEFINED_LDFLAGS :=
include $(BUILD_SHARED_LIBRARY)
