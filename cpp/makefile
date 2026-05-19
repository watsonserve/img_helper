#! /bin/make

OBJ_PATH=${shell pwd}/.tmp
DEP_PATH=${VCPKG_ROOT}/installed
LIB_PATH=${DEP_PATH}/lib
_C_FLAGS=-c -Os --std=c++20 -fPIC -ffunction-sections -fdata-sections -flto

UNAME_S := $(shell uname -sm)
ifeq ("$(UNAME_S)", "Linux x86_64")
	PLAT=x64-linux
endif
ifeq ("$(UNAME_S)", "Darwin arm64")
	PLAT=arm64-osx
endif

INC_PATH=${DEP_PATH}/${PLAT}/include
LIB_PATH=${DEP_PATH}/${PLAT}/lib

ifeq (${PLAT}, x64-linux)
	C_FLAGS=${_C_FLAGS} -I /usr/include -I /usr/include/x86_64-linux-gnu -I ${INC_PATH}
	SO_LDFLAGS=-shared -flto -Wl,-x -Wl,--gc-sections -L ${LIB_PATH} \
		-Wl,-Bstatic -lpng -ljpeg -lraw_r -lwebp -lheif -lexiv2 -lsharpyuv -llcms2 -lx265 -lde265 -lINIReader -linih \
		-Wl,-Bdynamic -lz
	LDFLAGS=-flto -Wl,-x -Wl,--gc-sections -lz
endif

ifeq (${PLAT}, arm64-osx)
	C_FLAGS=${_C_FLAGS} -I ${INC_PATH}
	LIBS=${LIB_PATH}/libpng.a \
		${LIB_PATH}/libjpeg.a \
		${LIB_PATH}/libraw_r.a \
		${LIB_PATH}/libwebp.a \
		${LIB_PATH}/libheif.a \
		${LIB_PATH}/libexiv2.a \
		${LIB_PATH}/libsharpyuv.a \
		${LIB_PATH}/liblcms2.a \
		${LIB_PATH}/libx265.a \
		${LIB_PATH}/libde265.a \
		${LIB_PATH}/libINIReader.a \
		${LIB_PATH}/libinih.a
	SO_LDFLAGS=${LIBS} -shared -flto -Wl,-x -Wl,--dead_strip -L /usr/lib -liconv -lz
	LDFLAGS=-flto -Wl,-x -Wl,-dead_strip
endif

ifeq ($(wildcard $(OBJ_PATH)),)
    $(shell mkdir -p $(OBJ_PATH))
endif

a.out : $(OBJ_PATH)/main.o libimghelper.so
	g++ -o $@ $^ $(LDFLAGS)
	strip -x a.out

libimghelper.so : $(OBJ_PATH)/img_decoder.o
	g++ -o $@ $^ $(SO_LDFLAGS)

$(OBJ_PATH)/img_decoder.o : img_decoder.cpp
	g++ $(C_FLAGS) -o $@ $^

$(OBJ_PATH)/main.o : main.cpp
	g++ $(C_FLAGS) -o $@ $^

clean:
	rm -rf .tmp
	rm libimghelper.so
	rm a.out