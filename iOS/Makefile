ARCHS = armv7
TARGET := iphone:clang:7.1:5.1.1
INSTALL_TARGET_PROCESSES = minecraftpe
THEOS_DEVICE_IP = 192.168.31.164

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = Better-0.11

Better-0.11_FILES = Tweak.xm main.cpp
Better-0.11_CFLAGS = -fobjc-arc
Better-0.11_CCFLAGS += -std=c++11 -stdlib=libc++
Better-0.11_LDFLAGS += -stdlib=libc++
Better-0.11_LIBRARIES = substrate

include $(THEOS_MAKE_PATH)/tweak.mk
