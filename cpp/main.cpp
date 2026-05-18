#include "img_helper.h"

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
