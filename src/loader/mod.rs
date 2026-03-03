use std::io::Read;
use std::error::Error;
use std::{fs, u8, path};
use rawler::imgop::raw;
use zip::read::{ZipArchive, ZipFile};
use libheif_rs::{ ColorSpace, HeifContext, LibHeif, RgbChroma };
use image::{DynamicImage, Rgb, Rgba, RgbaImage, RgbImage, ImageBuffer};
use zip::result::ZipError;
use rawler;
use mozjpeg::decompress;

const SUPPORTED_EXTS: [&str; 3] = ["heic", "jpg", "jpeg"];

fn read_primary(ctx: HeifContext<'_>) -> Result<DynamicImage, Box<dyn Error>> {
	let lib_heif = LibHeif::new();
	let handler = ctx.primary_image_handle()?;
	
	let heic_img: libheif_rs::Image = lib_heif.decode(
		&handler,
		ColorSpace::Rgb(RgbChroma::Rgb),
		None
	)?;
	let plane = heic_img.planes().interleaved.ok_or("get plane interleaved failed")?;

	let width = plane.width;
	let height = plane.height;
	// let stride = plane.stride;
	let buf = plane.data;
	let img: ImageBuffer<Rgb<u8>, Vec<u8>> = RgbImage::from_raw(
		width, height, buf.to_vec()
	).ok_or("build image buffer failed")?;

	Ok(DynamicImage::ImageRgb8(img))
}

fn export_zip_file(zf: &mut ZipFile<'_, fs::File>) -> Option<Vec<u8>> {
	let fsiz = zf.size() as usize;
    let mut dst = Vec::<u8>::with_capacity(fsiz);

	zf.read_to_end(&mut dst).ok().map(|_| dst)
}

fn get_ext_name(entry: &ZipFile<'_, fs::File>) -> Option<String> {
	let entry_name = entry.enclosed_name()?;
	let ext = entry_name.extension()?;
	let ext_str = ext.to_str()?;
	let ext_lower = ext_str.to_lowercase();
	if SUPPORTED_EXTS.contains(&ext_lower.as_str()) {
		Some(ext_lower)
	} else {
		None
	}
}

fn read_livp_primary(src: &str) -> Result<(Vec<u8>, bool), Box<dyn Error>> {
    // 1. 打开 ZIP 文件
    let file = fs::File::open(src)?;
    let mut archive = ZipArchive::new(file)?;
	let mut is_heic = false;
	let mut img: Option<Vec<u8>> = None;

	for i in 0..archive.len() {
		let mut entry = match archive.by_index(i) {
			Ok(entry) => entry,
            Err(_) => {
                continue;
            }
		};

		let Some(ext_name) = get_ext_name(&entry) else {
			continue;
		};
		let nxt_is_heic = "heic" == ext_name.as_str();
		if img.is_none() || !is_heic && nxt_is_heic {
			img = export_zip_file(&mut entry);
			is_heic = nxt_is_heic;
		}
	}

	img.map(|data| (data, is_heic)).ok_or(Box::new(ZipError::FileNotFound))
}

pub fn im_read_heic_primary(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	read_primary(HeifContext::read_from_file(src)?)
}

pub fn im_read_livp_primary(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	let (pic_result, is_heic) = read_livp_primary(src)?;
	let data = pic_result.as_slice();

	if is_heic {
		return read_primary(HeifContext::read_from_bytes(data)?);
	}
	Ok(image::load_from_memory(data)?)
}

pub fn im_read_jpg(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	let mut img = decompress::Decompress::new_path(src)
		.and_then(|op| op.rgb())?;
	let width = img.width();
    let height = img.height();
	let pixels: Vec<u8>= img.read_scanlines()?;
	mozjpeg::ALL_MARKERS

	let img_buffer: ImageBuffer<Rgb<u8>, Vec<u8>> = ImageBuffer::from_raw(
        width as u32, height as u32, pixels
	).ok_or("read jpg failed")?;
	Ok(DynamicImage::ImageRgb8(img_buffer))
}

pub fn im_read_cr2(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	let raw_img = rawler::decode_file(src)?;
	let info = format!("{:}, {:}, {:}", raw_img.model, raw_img.cpp, raw_img.bps);

	let width = raw_img.width;
	let height = raw_img.height;
	let pixels = raw_img.pixels_u16();
	let img_buffer: ImageBuffer<Rgb<u16>, Vec<u16>> = ImageBuffer::from_raw(
        width as u32, height as u32, pixels.to_vec()
	).ok_or(info)?;
	Ok(DynamicImage::ImageRgb16(img_buffer))
}

pub fn im_read_another(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	// let img = image::open(src)?;
	// let rgb_buf = img.to_rgb8();
	// Ok(DynamicImage::ImageRgb8(rgb_buf))
	Ok(image::open(src)?)
}

pub fn im_read(src: &str) -> Result<DynamicImage, Box<dyn Error>> {
	let ext_name = path::Path::new(src).extension()
		.and_then(|ext| ext.to_str())
		.ok_or("get ext name failed")?;

	let img = match ext_name.to_lowercase().as_str() {
		"cr2" => im_read_cr2(src),
		"heic" => im_read_heic_primary(src),
		"livp" => im_read_livp_primary(src),
		"jpg"|"jpeg" => im_read_jpg(src),
		_ => im_read_another(src)
	}?;
	Ok(img)
}
