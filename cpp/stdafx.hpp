#ifndef _STDAFX_HPP_
#define _STDAFX_HPP_

#include <iostream>
#include <string>
#include <vector>
#include <format>
#include <exiv2/exiv2.hpp>
#include <libraw/libraw.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <setjmp.h>
#include <sys/mman.h>
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <libheif/heif.h>
#include <jpeglib.h>
#include <webp/encode.h>
#include <png.h>

enum img_typ_t
{
    UNKNOW = 0,
    JPEG = 1,
    PNG,
    TIFF,
    GIF,
    HEIC,
    WEBP,
    RAW
};

struct area_t
{
    uint16_t width;
    uint16_t height;
    uint8_t *buf;
};

struct mem_stream_t
{
    off_t off;
    size_t siz;
    uint8_t *buf;
};

struct jpg_error_mgr {
    struct jpeg_error_mgr pub;
    jmp_buf setjmp_buffer;
};

#endif
