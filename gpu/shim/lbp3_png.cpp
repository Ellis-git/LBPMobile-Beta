// SPDX-License-Identifier: GPL-2.0-or-later
#include "lbp3_png.h"

#include <cstdio>
#include <cstring>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"

namespace Lbp3Png {

namespace {
constexpr int kMaxSide = 4096; // save icons are 228x128; anything far larger is not one
}

bool DecodeRgba(const unsigned char* data, size_t size, Image& out) {
    out = {};
    if (!data || !size || size > (64u << 20)) {
        return false;
    }
    int w = 0;
    int h = 0;
    int comp = 0;
    stbi_uc* rgba = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(data),
                                          static_cast<int>(size), &w, &h, &comp, 4);
    if (!rgba || w <= 0 || h <= 0 || w > kMaxSide || h > kMaxSide) {
        if (rgba) stbi_image_free(rgba);
        return false;
    }
    out.width = w;
    out.height = h;
    out.rgba.assign(rgba, rgba + (static_cast<size_t>(w) * static_cast<size_t>(h) * 4));
    stbi_image_free(rgba);
    return true;
}

bool LoadRgba(const char* path, Image& out) {
    out = {};
    FILE* file = path ? std::fopen(path, "rb") : nullptr;
    if (!file) {
        return false;
    }
    std::vector<unsigned char> bytes;
    unsigned char chunk[65536];
    size_t n;
    while ((n = std::fread(chunk, 1, sizeof(chunk), file)) > 0 && bytes.size() <= (64u << 20)) {
        bytes.insert(bytes.end(), chunk, chunk + n);
    }
    std::fclose(file);
    return DecodeRgba(bytes.data(), bytes.size(), out);
}

} // namespace Lbp3Png
