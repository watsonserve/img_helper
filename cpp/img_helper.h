#ifndef _IMG_DECODER_HPP_
#define _IMG_DECODER_HPP_

#include "stdafx.hpp"

#ifdef __cplusplus
extern "C" {
#endif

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

int decode(struct rgb_img_t &img, struct meta_t &meta, const char *src_file);

#ifdef __cplusplus
}
#endif

#endif
