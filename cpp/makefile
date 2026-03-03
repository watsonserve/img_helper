#! /bin/make

C_FLAGS=-c -O3 --std=c++20 $(shell pkg-config --cflags exiv2 libheif libjpeg libraw libpng libwebp)

# LIB_FLAGS=-L /usr/lib/x86_64-linux-gnu \
# 	-Wl,-Bstatic -lpng -ljpeg -lraw -lwebp \
# 	-Wl,-Bdynamic -lexiv2 -lheif -lz -lsharpyuv -lgomp -llcms2
LIB_FLAGS=$(shell pkg-config --libs exiv2 libheif libjpeg libraw libpng libwebp)

a.out : img_decoder.o main.o
	g++ -o $@ $^ $(LIB_FLAGS)

img_decoder.o : img_decoder.cpp
	g++ $(C_FLAGS) -o $@ $^

main.o : main.cpp
	g++ $(C_FLAGS) -o $@ $^
