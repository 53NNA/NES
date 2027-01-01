ROOT_MK_PATH := $(call my-dir)
include $(ROOT_MK_PATH)/../vendor/SDL2-2.32.10/Android.mk
LOCAL_PATH := $(ROOT_MK_PATH)
include $(CLEAR_VARS)
LOCAL_MODULE := main
# The CPU, graphics and sound chips call across files millions of times a second.
# Let the linker inline those calls. entry.cpp exports SDL_main explicitly.
LOCAL_CPPFLAGS := -std=c++17 -O3 -flto -fvisibility=hidden
LOCAL_LDFLAGS := -flto -O3
LOCAL_CPP_FEATURES := exceptions rtti
LOCAL_C_INCLUDES := $(LOCAL_PATH)/../.. $(LOCAL_PATH)/../vendor/SDL2-2.32.10/include
# Share the Bazel source tree. Only the entry point differs on Android.
NES_FILES := $(wildcard $(LOCAL_PATH)/../../src/*/*.cpp)
LOCAL_SRC_FILES := entry.cpp $(patsubst $(LOCAL_PATH)/%,%,$(filter-out %/app/main.cpp,$(NES_FILES)))
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -llog -landroid
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := padinput
LOCAL_SRC_FILES := padinput.cpp
LOCAL_CPPFLAGS := -std=c++17 -O2
LOCAL_CPP_FEATURES := exceptions
include $(BUILD_EXECUTABLE)
