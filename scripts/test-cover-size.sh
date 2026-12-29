#!/usr/bin/env bash
# Verify image caps without a window or GL context.
set -euo pipefail
app="$(cd "$(dirname "$0")/../packages/romakase-ui/app" && pwd)"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
cat >test.cpp <<'CPP'
#include "image.hpp"
#include <cassert>
#include <cstdio>
#include <jpeglib.h>

int main() {
    rk::DecodedImage img;
    const int w = 1440, h = 2160;
    std::vector<unsigned char> data(w*h*4, 117);
    assert(rk::write_png_rgba("test.png", w,h,data.data(),false));
    assert(rk::decode_image_file("test.png",img,960));
    assert(img.width == 640 && img.height == 960 && img.rgba.size() == 640*960*4);
    assert(img.rgba.front() == 117 && img.rgba.back() == 255);
    assert(rk::decode_image_file("test.png",img) && img.width == w && img.height == h);

    jpeg_compress_struct c{};
    jpeg_error_mgr err{};
    c.err = jpeg_std_error(&err);
    jpeg_create_compress(&c);
    auto* file = std::fopen("test.jpg","wb");
    assert(file);
    jpeg_stdio_dest(&c,file);
    c.image_width = 1200;
    c.image_height = 600;
    c.input_components = 3;
    c.in_color_space = JCS_RGB;
    jpeg_set_defaults(&c);
    jpeg_start_compress(&c,TRUE);
    auto* row = data.data();
    while (c.next_scanline < c.image_height) jpeg_write_scanlines(&c,&row,1);
    jpeg_finish_compress(&c);
    jpeg_destroy_compress(&c);
    std::fclose(file);
    assert(rk::decode_image_file("test.jpg",img,960));
    assert(img.width == 960 && img.height == 480 && img.rgba.size() == 960*480*4);
    assert(rk::decode_image_file("test.jpg",img,1) && img.width == 1 && img.height == 1);
}
CPP
"${CXX:-c++}" -std=c++20 -I"$app" -ffunction-sections -fdata-sections -Wl,--gc-sections \
    test.cpp "$app/image.cpp" $(pkg-config --cflags --libs sdl2 libpng libwebp libjpeg) -o test
./test
echo "Cover dimensions OK"
