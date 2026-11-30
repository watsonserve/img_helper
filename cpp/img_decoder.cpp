#include "img_helper.h"

int map_file(struct file_t &mfp, const char *src)
{
    int fd, err;
    size_t siz;
    uint8_t *buf;
    struct stat sb;

    fd = open(src, O_RDONLY);
    if (fd < 0) return errno;

    if (fstat(fd, &sb))
    {
        err = errno;
        goto clean_file;
    }
    if (sb.st_size < 1)
    {
        err = EINVAL;
        goto clean_file;
    }
    siz = sb.st_size;
    buf = (uint8_t *)mmap(nullptr, siz, PROT_READ, MAP_PRIVATE, fd, 0);
    if (MAP_FAILED == buf)
    {
        err = errno;
        goto clean_file;
    }
    mfp.fd = fd;
    mfp.siz = siz;
    mfp.buf = buf;
    return 0;
clean_file:
    close(fd);
    return err;
}

void unmap_file(struct file_t &mfp)
{
    munmap(mfp.buf, mfp.siz);
    close(mfp.fd);
}

// return ms
int64_t dmsToSec(const Exiv2::Exifdatum &r, const std::string &direction)
{
    if (direction.empty()) return 1296000000;

    Exiv2::Rational d = r.toRational(0);
    Exiv2::Rational m = r.toRational(1);
    Exiv2::Rational s = r.toRational(2);
    int64_t sec = d.first * 3600000 + m.first * 60000 + s.first * 1000 / s.second;
    return ("S" == direction || "W" == direction) ? 0 - sec : sec;
}

enum img_typ_t img_type(const std::string &mime)
{
    if (mime.starts_with("image/x-")) return RAW;

    std::string prefix = "image/";
    if (mime.compare(0, prefix.length(), prefix)) return UNKNOW;

    std::string type = mime.substr(prefix.length());
    if ("jpeg" == type) return JPEG;
    if ("png" == type) return PNG;
    if ("heic" == type) return HEIC;
    if ("webp" == type) return WEBP;
    if ("gif" == type) return GIF;
    if ("tiff" == type) return TIFF;

    return UNKNOW;
}

void get_meta(struct meta_t &meta, struct file_t &mfp)
{
    meta.typ = UNKNOW;
    try {
        auto src_image = Exiv2::ImageFactory::open(mfp.buf, mfp.siz);
        src_image->readMetadata();
        meta.typ = img_type(src_image->mimeType());
        Exiv2::ExifData &exifData = src_image->exifData();

        meta.model = exifData["Exif.Image.Model"].toString(); // 相機型號
        meta.lens_model = exifData["Exif.Photo.LensModel"].toString(); // 鏡頭型號
        // GPS 緯度
        meta.latitude = dmsToSec(
            exifData["Exif.GPSInfo.GPSLatitude"],
            exifData["Exif.GPSInfo.GPSLatitudeRef"].toString()
        );
        // GPS 經度
        meta.longitude = dmsToSec(
            exifData["Exif.GPSInfo.GPSLongitude"],
            exifData["Exif.GPSInfo.GPSLongitudeRef"].toString()
        );
        meta.iso_speed_ratings = exifData["Exif.Photo.ISOSpeedRatings"].toInt64(); // ISO 感光度
        meta.f_number = exifData["Exif.Photo.FNumber"].toFloat(); // 光圈值（F-number）
        meta.exposure_time = exifData["Exif.Photo.ExposureTime"].toRational(); // 曝光時間（快門速度）
        meta.date_time_original = exifData["Exif.Photo.DateTimeOriginal"].toString(); // 拍攝時間

        meta.orientation = exifData["Exif.Image.Orientation"].toInt64();
        printf("o: %d, %s\n", meta.orientation, exifData["Exif.Image.TStop"].toString().c_str());

        float y = exifData["Exif.Photo.FocalPlaneYResolution"].toFloat(); // 垂直方向每單位長度像素數
        uint32_t u = exifData["Exif.Photo.FocalPlaneResolutionUnit"].toInt64(); // 單位（inch 或 cm）
        int64_t h = exifData["Exif.Photo.PixelYDimension"].toInt64(); // 圖像高度（像素）
        float sensor_h = h / y;
        switch (u) {
            case 2:
                sensor_h *= 25.4;
                break;
            case 3:
                sensor_h *= 10;
                break;
            default:
                sensor_h = 0;
                break;
        }
        uint32_t full_focal = exifData["Exif.Photo.FocalLengthIn35mmFilm"].toInt64(); // 焦距
        int32_t real_focal = exifData["Exif.Photo.FocalLength"].toInt64();
        if (-1 != full_focal)
        {
            meta.focal_length = full_focal;
        }
        else if (std::abs(sensor_h - 24) < 0.5)
        {
            meta.focal_length = real_focal;
        }
        else if (sensor_h && 0 < real_focal)
        {
            meta.focal_length = real_focal * 24 / sensor_h;
        }
    } catch (const Exiv2::Error&) {

    }
}

int decode_raw(rgb_img_t &img, struct file_t &mfp)
{
    int err;
    size_t len;
    LibRaw rawProcessor;
    libraw_processed_image_t *image = nullptr;

    // 1. 打开 RAW 文件
    err = rawProcessor.open_buffer(mfp.buf, mfp.siz);
    if (LIBRAW_SUCCESS != err) return err;

    // 2. 解包原始数据
    err = rawProcessor.unpack();
    if (LIBRAW_SUCCESS != err) goto clean_processor;

    // 3. 设置后处理参数（可选）
    rawProcessor.imgdata.params.output_bps = 8;       // 输出 8-bit
    rawProcessor.imgdata.params.output_color = 1;     // sRGB 色彩空间
    rawProcessor.imgdata.params.use_auto_wb = 0;      // 自动白平衡
    rawProcessor.imgdata.params.use_camera_wb = 1;    // 使用相機內建白平衡
    rawProcessor.imgdata.params.no_auto_bright = 0;   // 禁用自动亮度调整（避免过曝）
    rawProcessor.imgdata.params.exp_correc = 1;       // 啟用曝光校正

    // 4. 执行后处理
    err = rawProcessor.dcraw_process();
    if (LIBRAW_SUCCESS != err) goto clean_processor;

    // 5. 获取图像尺寸
    image = rawProcessor.dcraw_make_mem_image(&err);
    if (!image) goto clean_processor;

    // std::cerr << "Unexpected image type\n";
    if (
        LIBRAW_IMAGE_BITMAP != image->type
        || 3 != image->colors
        || 8 != image->bits
    ) goto clean_img;

    len = image->width * image->height * 3;
    img.channels = 3;
    img.width = image->width;
    img.height = image->height;
    img.buf.resize(len);
    if (!memcpy(img.buf.data(), image->data, len))
    {
        err = errno;
    }

clean_img:
    LibRaw::dcraw_clear_mem(image);
clean_processor:
    rawProcessor.recycle();
    return err;
}

int decode_heic(rgb_img_t &img, struct file_t &mfp)
{
    heif_context* ctx = nullptr;
    heif_image_handle* handle = nullptr;
    heif_image* heif_img = nullptr;
    heif_error err;
    size_t len, row_bytes, stride_size, width_size, height_size;
    const uint8_t* data = nullptr;
    int err_no = 0, width, height, stride;

    if (nullptr == mfp.buf || mfp.siz < 1) return -1;
    ctx = heif_context_alloc();
    if (nullptr == ctx) return -1;
    err = heif_context_read_from_memory(ctx, mfp.buf, mfp.siz, nullptr);
    if (heif_error_Ok != err.code)
    {
        puts("heif_context_read_from_memory");
        err_no = err.code;
        goto clean;
    }

    err = heif_context_get_primary_image_handle(ctx, &handle);
    if (heif_error_Ok != err.code)
    {
        puts("heif_context_get_primary_image_handle");
        err_no = err.code;
        goto clean;
    }
    err = heif_decode_image(handle, &heif_img, heif_colorspace_RGB, heif_chroma_interleaved_RGB, nullptr);
    if (heif_error_Ok != err.code)
    {
        puts("heif_decode_image");
        err_no = err.code;
        goto clean;
    }
    if (nullptr == heif_img)
    {
        err_no = -1;
        goto clean;
    }
    width = heif_image_get_width(heif_img, heif_channel_interleaved);
    height = heif_image_get_height(heif_img, heif_channel_interleaved);
    data = heif_image_get_plane_readonly(heif_img, heif_channel_interleaved, &stride);
    if (
        nullptr == data
        || width < 1
        || height < 1
        || width > 65535
        || height > 65535
        || stride < 0
    )
    {
        err_no = -1;
        goto clean;
    }
    width_size = static_cast<size_t>(width);
    height_size = static_cast<size_t>(height);
    stride_size = static_cast<size_t>(stride);
    if (
        width_size > static_cast<size_t>(-1) / 3
        || (row_bytes = width_size * 3) > stride_size
        || height_size > static_cast<size_t>(-1) / row_bytes
        || (1 < height_size && stride_size > (static_cast<size_t>(-1) - row_bytes) / (height_size - 1))
    )
    {
        err_no = -1;
        goto clean;
    }
    len = row_bytes * height_size;
    img.channels = 3;
    img.buf.resize(len);
    img.width = width;
    img.height = height;
    for (size_t y = 0; y < height_size; ++y)
    {
        memcpy(img.buf.data() + y * row_bytes, data + y * stride_size, row_bytes);
    }
clean:
    if (nullptr != heif_img) heif_image_release(heif_img);
    if (nullptr != handle) heif_image_handle_release(handle);
    heif_context_free(ctx);
    return err_no;
}

void my_error_exit(j_common_ptr cinfo)
{
    jpg_error_mgr *jem = (jpg_error_mgr *)cinfo->err;
    // (*jem->pub.output_message)(cinfo);
    longjmp(jem->setjmp_buffer, 1);
}

void memcpy_reverse(uint8_t *dst, uint8_t *src, size_t cnt, size_t unit)
{
    dst += (cnt - 1) * unit;
    for (; 0 < cnt; cnt--)
    {
        memcpy(dst, src, unit);
        dst -= unit;
        src += unit;
    }
}

void memcpy_col(area_t *dst, uint8_t *src, size_t col, size_t unit)
{
    size_t cnt = dst->height;
    size_t step = dst->width * unit;
    uint8_t *buf = dst->buf + col * unit;

    for (; 0 < cnt; cnt--)
    {
        memcpy(buf, src, unit);
        buf += step;
        src += unit;
    }
}

void memcpy_col_reverse(area_t *dst, uint8_t *src, size_t col, size_t unit)
{
    size_t cnt = dst->height;
    size_t step = dst->width * unit;
    uint8_t *buf = dst->buf + col * unit + (cnt - 1) * step;

    for (; 0 < cnt; cnt--)
    {
        memcpy(buf, src, unit);
        buf -= step;
        src += unit;
    }
}

int decode_jpg(rgb_img_t &img, struct file_t &mfp)
{
    struct jpeg_decompress_struct cinfo;
    struct jpg_error_mgr jerr;

    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = my_error_exit;

    if (setjmp(jerr.setjmp_buffer))
    {
        jpeg_destroy_decompress(&cinfo);
        return -1;
    }

    jpeg_create_decompress(&cinfo);
    jpeg_mem_src(&cinfo, mfp.buf, mfp.siz);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    int channels = cinfo.output_components; // 3=RGB, 1=Grayscale
    uint64_t width = cinfo.output_width;
    uint64_t height = cinfo.output_height;
    uint64_t row_channels = width * channels;
    int orientation = img.orientation;
    bool w_h_swap = 5 <= orientation && orientation <= 8;
    img.channels = channels;
    img.width = w_h_swap ? height : width;
    img.height = w_h_swap ? width : height;
    img.buf.resize(height * row_channels);
    JSAMPARRAY buffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, row_channels, 1);

    struct area_t out = { img.width, img.height, (uint8_t *)img.buf.data() };

    while (cinfo.output_scanline < cinfo.output_height)
    {
        int num = cinfo.output_scanline;
        jpeg_read_scanlines(&cinfo, buffer, 1);
        switch (orientation)
        {
            case 7: // 水平翻轉 + 順時針 90°
                num = cinfo.output_height - num - 1;
            case 6: // 逆時針90deg矯正
                memcpy_col_reverse(&out, *buffer, num, channels);
                break;
            case 8: // 順時針90deg矯正
                num = cinfo.output_height - num - 1;
            case 5: // 水平翻轉 + 逆時針90deg
                memcpy_col(&out, *buffer, num, channels);
                break;
            case 3: // 180deg
                num = cinfo.output_height - num - 1;
            case 2: // 水平翻轉
                memcpy_reverse(img.buf.data() + num * row_channels, *buffer, width, channels);
                break;
            case 4: // 垂直翻轉
                num = cinfo.output_height - num - 1;
            default: // 正常
                memcpy(img.buf.data() + num * row_channels, *buffer, row_channels);
                break;
        }
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    return 0;
}

/**
 * quality: 0-80
 */
static int write_all(int fd, const uint8_t *buf, size_t size)
{
    off_t offset = 0;

    if (size < 1 || NULL == buf) return EINVAL;

    while (0 < size)
    {
        ssize_t len = pwrite(fd, buf, size, offset);
        if (0 > len)
        {
            if (EINTR == errno) continue;
            return errno;
        }
        if (0 == len) return EIO;
        buf += len;
        size -= (size_t)len;
        offset += len;
    }
    return 0;
}

int encode_webp(const char *dst, rgb_img_t &img, bool lossless, float quality)
{
    WebPConfig config;
    // 輸入圖片資料（RGB）
    WebPPicture pic;
    // 輸出緩衝區
    WebPMemoryWriter writer;
    int write_result = EIO;
    int fd, ok = 0;

    if (!WebPConfigPreset(&config, WEBP_PRESET_DEFAULT, quality))
    {
        printf("preset\n");
        return -1;
    }
    config.lossless = +lossless;
    config.method = 2; // quality/speed trade-off (0=fast, 6=slower-better)
    config.target_size = 1024*1024; // 1MB

    if (!WebPPictureInit(&pic))
    {
        printf("pic init\n");
        return -1;
    }

    pic.width = img.width;
    pic.height = img.height;
    pic.use_argb = 0;  // 使用 YUV（更高效）

    bool succ = false;
    switch (img.channels)
    {
        case 3:
            // 匯入 RGB 資料
            succ = WebPPictureImportRGB(&pic, img.buf.data(), img.width * 3);
            break;
        case 4:// 匯入 RGBA 資料
            succ = WebPPictureImportRGBA(&pic, img.buf.data(), img.width * 4);
            break;
        default:
            break;
    }
    if (!succ)
    {
        printf("import failed\n");
        WebPPictureFree(&pic);
        return -1;
    }
    

    WebPMemoryWriterInit(&writer);
    pic.writer = WebPMemoryWrite;
    pic.custom_ptr = &writer;

    // 執行編碼
    ok = WebPEncode(&config, &pic);
    WebPPictureFree(&pic);

    if (!ok)
    {
        printf("not ok\n");
        goto webp_encode_end;
    }

    // 寫入檔案
    fd = open(dst, O_WRONLY|O_CREAT|O_TRUNC, 0660);
    if (-1 != fd)
    {
        printf("created file\n");
        write_result = write_all(fd, writer.mem, writer.size);
        close(fd);
    }

webp_encode_end:
    WebPMemoryWriterClear(&writer);
    return 0 == write_result ? 0 : -1;
}

size_t mem_stream_read(struct mem_stream_t *m_stream, uint8_t *dst_buf, size_t len)
{
    off_t off = m_stream->off;
    size_t remaining = m_stream->siz - off;

    if (!m_stream || !m_stream->buf || !dst_buf || m_stream->siz < 1) return -1;
    if (len < 1 || remaining < 1) return 0;

    if (remaining < len)
    {
        len = remaining;
    }

    const uint8_t *src = m_stream->buf + off;
    if (!memcpy(dst_buf, src, len)) return -1;

    m_stream->off += len;
    return len;
}

void png_mem_read_fn(png_structp png_ptr, png_bytep out_data, png_size_t length)
{
    struct mem_stream_t *m_stream = (struct mem_stream_t *)png_get_io_ptr(png_ptr);
    size_t read_len = mem_stream_read(m_stream, out_data, length);
    if (read_len < length) png_error(png_ptr, "Read beyond buffer");
}

int decode_png_from_memory(struct rgb_img_t &img, struct file_t &mfp)
{
    uint32_t width, height;
    uint8_t color_type, bit_depth, channels, has_alpha;
    size_t row_bytes;
    png_structp png_ptr;
    png_infop info_ptr;
    struct mem_stream_t ms = { 0, mfp.siz, mfp.buf };
    std::vector<uint8_t *> row_pointers;

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png_ptr) return -1;

    info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr)
    {
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);
        return -2;
    }

    // 設定錯誤跳轉（必須在所有 png_* 呼叫前）
    if (setjmp(png_jmpbuf(png_ptr)))
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
        return -3; // libpng 內部錯誤
    }

    // 綁定自訂讀函數
    png_set_read_fn(png_ptr, &ms, png_mem_read_fn);
    // 告訴 libpng 我們已經檢查了前 8 bytes
    png_set_sig_bytes(png_ptr, 8);
    ms.off = 8;

    // 讀取圖像資訊
    png_read_info(png_ptr, info_ptr);

    width = png_get_image_width(png_ptr, info_ptr);
    height = png_get_image_height(png_ptr, info_ptr);
    color_type = png_get_color_type(png_ptr, info_ptr);
    bit_depth = png_get_bit_depth(png_ptr, info_ptr);

    // 安全檢查：防止惡意超大圖像
    if (width == 0 || height == 0 || width > 65535 || height > 65535)
    {
        png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
        return -4;
    }

    // 設定轉換規則（統一輸出為 8-bit RGB/RGBA）
    if (16 == bit_depth) png_set_strip_16(png_ptr); // 轉為 8-bit

    // 調色盤 -> RGB
    if (PNG_COLOR_TYPE_PALETTE == color_type) png_set_palette_to_rgb(png_ptr);
    // 灰度圖補全8位
    if (PNG_COLOR_TYPE_GRAY == color_type && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptr);

    has_alpha = (color_type & PNG_COLOR_MASK_ALPHA) ? 1 : 0;
    // 透明數據塊 -> alpha 通道
    if (!has_alpha && png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
    {
        has_alpha = 1;
        png_set_tRNS_to_alpha(png_ptr);
    }
    png_read_update_info(png_ptr, info_ptr);

    // 分配輸出緩衝區
    row_bytes = png_get_rowbytes(png_ptr, info_ptr);
    img.buf.resize(row_bytes * height);
    img.channels = ((color_type & PNG_COLOR_MASK_COLOR) ? 3 : 1) + has_alpha;
    img.width = width;
    img.height = height;

    // Step 8: 設定行指針並讀取
    row_pointers.resize(height);
    for (uint32_t i = 0; i < height; i++)
    {
        row_pointers[i] = img.buf.data() + i * row_bytes;
    }

    png_read_image(png_ptr, row_pointers.data());

    // 清理
    png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
    return 0;
}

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