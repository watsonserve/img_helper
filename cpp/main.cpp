#include "img_decoder.hpp"

int decode(struct rgb_img_t &img, struct meta_t &meta, const char *src_file)
{
    struct file_t mfp;
    int err;
    uint16_t width, height;

    // 1. 打开 RAW 文件
    err = map_file(mfp, src_file);
    if (err) return err;

    get_meta(meta, mfp);
    img.orientation = meta.orientation;

    switch (meta.typ)
    {
    case RAW:
        err = decode_raw(img, mfp);
        break;
    case HEIC:
        err = decode_heic(img, mfp);
        break;
    case JPEG:
        err = decode_jpg(img, mfp);
        break;
    case PNG:
        err = decode_png_from_memory(img, mfp);
        break;
    default:
        err = -1;
        break;
    }

    unmap_file(mfp);
    return err;
}

/*
{
    i: string;
    o: { q: number; f: string; }[];
}
*/

std::string rational_to_str(Exiv2::Rational &r)
{
    if (r.first < 0 || r.second < 0)
    {
        return std::string("[]");
    }
    return std::format("[{}, {}]", r.first, r.second);
}

std::string gps_to_str(int32_t longitude, int32_t latitude)
{
    if (324000000 < latitude || 648000000 < longitude)
    {
        return std::string("[]");
    }
    return std::format("[{}, {}]", longitude, latitude);
}

int main(int argc, char *argv[])
{
    struct rgb_img_t img;
    struct meta_t meta;
    int err, lossless = 0;
    float q;

    if (argc < 4) return 1;

    sscanf(argv[1], "%d", &lossless);
    sscanf(argv[2], "%f", &q);

    const char *dst = argv[3];
    const char *src = argv[4];

    err = decode(img, meta, src);
    if (err)
    {
        printf("%d, %s\n", err, strerror(err));
        return 1;
    }

    printf("{ \"w\": %d, \"h\": %d, \"model\":\"%s\", \"lens\": \"%s\",\
 \"GPS\": %s, \"c_time\": \"%s\", \"focal\": %u, \"f\": %g, \"exp\": %s, \"iso\": %d }\n",
        img.width, img.height,
        meta.model.c_str(), meta.lens_model.c_str(),
        gps_to_str(meta.longitude, meta.latitude).c_str(), meta.date_time_original.c_str(),
        meta.focal_length, meta.f_number, rational_to_str(meta.exposure_time).c_str(), meta.iso_speed_ratings
    );

    err = encode_webp(dst, img, !!lossless, q);
    if (err)
    {
        printf("%d, %s\n", err, strerror(err));
        return 1;
    }

    return 0;
}
