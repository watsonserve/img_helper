CXX ?= g++
STRIP ?= strip

REPO_ROOT := $(abspath $(CURDIR)/..)
OBJ_PATH := .tmp
OS := $(shell uname -s)
ARCH := $(shell uname -m)

VCPKG_INSTALLED_DIR ?= $(if $(VCPKG_ROOT),$(VCPKG_ROOT)/installed,$(REPO_ROOT)/vcpkg_installed)

ifndef VCPKG_TRIPLET
ifeq ($(OS)-$(ARCH),Linux-x86_64)
VCPKG_TRIPLET := x64-linux
else ifeq ($(OS)-$(ARCH),Linux-aarch64)
VCPKG_TRIPLET := arm64-linux
else ifeq ($(OS)-$(ARCH),Darwin-x86_64)
VCPKG_TRIPLET := x64-osx
else ifeq ($(OS)-$(ARCH),Darwin-arm64)
VCPKG_TRIPLET := arm64-osx
else
$(error Unsupported platform: $(OS) $(ARCH); set VCPKG_TRIPLET explicitly)
endif
endif

INC_PATH := $(VCPKG_INSTALLED_DIR)/$(VCPKG_TRIPLET)/include
LIB_PATH := $(VCPKG_INSTALLED_DIR)/$(VCPKG_TRIPLET)/lib

CXXFLAGS ?= -Os
override CXXFLAGS += -std=c++20 -fPIC -ffunction-sections -fdata-sections -flto
override CPPFLAGS += -I$(INC_PATH)
override LDFLAGS += -flto -Wl,-x -Wl,--gc-sections

HEADERS := img_helper.h stdafx.hpp

ifeq ($(OS),Linux)
SO_LDFLAGS := -shared $(LDFLAGS) \
	-L$(LIB_PATH) \
	-Wl,-Bstatic -lpng -ljpeg -lraw_r -lwebp -lheif -lexiv2 -lsharpyuv -llcms2 -lde265 -lINIReader -linih \
	-Wl,-Bdynamic -lz
APP_LDFLAGS := $(LDFLAGS) -lz -Wl,-rpath,'$$ORIGIN'
else ifeq ($(OS),Darwin)
STATIC_LIBS := \
	$(LIB_PATH)/libpng.a \
	$(LIB_PATH)/libjpeg.a \
	$(LIB_PATH)/libraw_r.a \
	$(LIB_PATH)/libwebp.a \
	$(LIB_PATH)/libheif.a \
	$(LIB_PATH)/libexiv2.a \
	$(LIB_PATH)/libsharpyuv.a \
	$(LIB_PATH)/liblcms2.a \
	$(LIB_PATH)/libde265.a \
	$(LIB_PATH)/libINIReader.a \
	$(LIB_PATH)/libinih.a
SO_LDFLAGS := $(STATIC_LIBS) -shared -flto -Wl,-x -Wl,-dead_strip -L/usr/lib -liconv -lz
APP_LDFLAGS := -flto -Wl,-x -Wl,-dead_strip -Wl,-rpath,@executable_path
endif

.PHONY: all clean

all: a.out

a.out: $(OBJ_PATH)/main.o libimghelper.so
	$(CXX) -o $@ $^ $(APP_LDFLAGS)
	$(STRIP) -x $@

libimghelper.so: $(OBJ_PATH)/img_decoder.o
	$(CXX) -o $@ $^ $(SO_LDFLAGS)

$(OBJ_PATH)/img_decoder.o: img_decoder.cpp $(HEADERS) | $(OBJ_PATH)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

$(OBJ_PATH)/main.o: main.cpp $(HEADERS) | $(OBJ_PATH)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

$(OBJ_PATH):
	mkdir -p $@

clean:
	$(RM) -r $(OBJ_PATH) libimghelper.so a.out
