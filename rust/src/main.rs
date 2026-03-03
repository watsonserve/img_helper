use std::{env, fs};
use webp::{Encoder};
mod loader;

fn main() {
	let args: Vec<String> = env::args().collect();
	if args.len() < 4 {
		return;
	}
	let quality: f32 = args[1].as_str().parse().unwrap();
	let dst = args[2].as_str();
	let src = args[3].as_str();

	let img = loader::im_read(src).unwrap();
	// img.save_with_format(dst, image::ImageFormat::Jpeg).unwrap();
	let encoder = Encoder::from_image(&img).unwrap();
	let buf = encoder.encode(quality).to_vec();
	fs::write(dst, buf.as_slice()).unwrap();
}
