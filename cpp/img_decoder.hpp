#ifndef _IMG_DECODER_HPP_
#define _IMG_DECODER_HPP_

#include <iostream>
#include <string>
#include <vector>
#include <exiv2/exiv2.hpp>
#include <libraw/libraw.h>

#ifdef __cplusplus
extern "C" {
#endif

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

int64_t dmsToSec(const Exiv2::Exifdatum &r, const std::string &direction);

enum img_typ_t img_type(const std::string &mime);

void my_error_exit(j_common_ptr cinfo);

void memcpy_reverse(uint8_t *dst, uint8_t *src, size_t cnt, size_t unit);

void memcpy_col(area_t *dst, uint8_t *src, size_t col, size_t unit);

void memcpy_col_reverse(area_t *dst, uint8_t *src, size_t col, size_t unit);

size_t mem_stream_read(struct mem_stream_t *m_stream, uint8_t *dst_buf, size_t len);

void png_mem_read_fn(png_structp png_ptr, png_bytep out_data, png_size_t length);

// public:

struct meta_t
{
    enum img_typ_t typ;
    std::string model; // 相機型號
    std::string lens_model; // 鏡頭型號
    std::string date_time_original; // 拍攝時間
    int64_t latitude; // GPS 緯度
    int64_t longitude; // GPS 經度
    int32_t iso_speed_ratings; // ISO 感光度
    int32_t focal_length; // 焦距
    float f_number; // 光圈值（F-number）
    int32_t orientation; // 方向
    Exiv2::Rational exposure_time; // 曝光時間（快門速度）
};

struct rgb_img_t
{
    uint16_t width;
    uint16_t height;
    int orientation;
    int channels; // gray = 1, gray_alpha = 2, rgb = 3, rgba = 4
    std::vector<uint8_t> buf;
};

struct file_t
{
    int fd;
    size_t siz;
    uint8_t *buf;
};

int map_file(struct file_t &mfp, const char *src);

void unmap_file(struct file_t &mfp);

void get_meta(struct meta_t &meta, struct file_t &mfp);

int decode_raw(rgb_img_t &img, struct file_t &mfp);

int decode_heic(rgb_img_t &img, struct file_t &mfp);

int decode_jpg(rgb_img_t &img, struct file_t &mfp);

int decode_png_from_memory(struct rgb_img_t &img, struct file_t &mfp);

int encode_webp(const char *dst, rgb_img_t &img, bool lossless, float quality);

#ifdef __cplusplus
}
#endif

#endif
