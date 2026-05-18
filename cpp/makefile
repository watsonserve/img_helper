#! /bin/make

OBJ_PATH=${shell pwd}/.tmp
DEP_PATH=/usr/local/vcpkg/installed/arm64-osx
LIB_PATH=${DEP_PATH}/lib
C_FLAGS=-c -Os --std=c++20 -fPIC -ffunction-sections -fdata-sections -flto -I ${DEP_PATH}/include

LIBS=${LIB_PATH}/libpng.a \
	${LIB_PATH}/libjpeg.a \
	${LIB_PATH}/libraw_r.a \
	${LIB_PATH}/libwebp.a \
	${LIB_PATH}/libexiv2.a \
	${LIB_PATH}/libheif.a \
	${LIB_PATH}/libz.a \
	${LIB_PATH}/libsharpyuv.a \
	${LIB_PATH}/liblcms2.a \
	${LIB_PATH}/libx265.a \
	${LIB_PATH}/libde265.a \
	${LIB_PATH}/libinih.a \
	${LIB_PATH}/libINIReader.a
SO_LDFLAGS=${LIBS} -shared -flto -Wl,-x -Wl,-dead_strip -L /usr/lib -liconv

LDFLAGS=-flto -Wl,-x -Wl,-dead_strip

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