
#include "assetloader/AssetLoader.hpp"

#include "fileio/fio.hpp"
#include "third_parties/stb_image.h"

#include <cstdint>
#include <climits>
#include <cstring>
#include <cstdlib>

#include <limits>
#include <vector>
#include <string>

namespace assetloader {

namespace {

std::string error_message;

constexpr std::uint64_t MAX_IMAGE_PIXELS = 64ULL * 1024ULL * 1024ULL;

std::uint32_t read_u32_be(const unsigned char* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) |
           static_cast<std::uint32_t>(p[3]);
}

bool load_file_bytes(
    const std::string& path,
    std::vector<unsigned char>& output
){
    fio::file file(path);

    if (!file.exists) {
        error_message = "File does not exist: " + path;
        return false;
    }

    std::string contents = file.read();

    if (file.has_error()) {
        error_message = file.last_error();
        return false;
    }

    if (contents.empty()) {
        error_message = "File is empty: " + path;
        return false;
    }

    if (contents.size() > static_cast<std::size_t>(INT_MAX)) {
        error_message = "File is too large";
        return false;
    }

    output.assign(contents.begin(), contents.end());

    return true;
} 

bool decode_qoi(
    const unsigned char* bytes,
    std::size_t size,
    BufferedImage& output
) {
    if (size < 22 || bytes[0] != 'q' ||
        bytes[1] != 'o' || bytes[2] != 'i' || bytes[3] != 'f') {
        return false;
    }

    const std::uint32_t width = read_u32_be(bytes + 4);
    const std::uint32_t height = read_u32_be(bytes + 8);

    if (width == 0 || height == 0 ||
        static_cast<std::uint64_t>(width) * height > MAX_IMAGE_PIXELS) {
        error_message = "Invalid QOI dimensions";
        return false;
    }

    const unsigned char channels = bytes[12];

    if (channels != 3 && channels != 4) {
        error_message = "Invalid QOI channel count";
        return false;
    }

    if (bytes[13] > 1) {
        error_message = "Invalid QOI colorspace";
        return false;
    }

    if (size < 22) {
        error_message = "Truncated QOI file";
        return false;
    }

    if (!output.create(width, height)) {
        error_message = "Could not allocate QOI image";
        return false;
    }

    struct QOIPixel {
        unsigned char r, g, b, a;
    };

    QOIPixel index[64] = {};
    QOIPixel pixel = {0, 0, 0, 255};

    std::size_t pos = 14;
    const std::uint64_t pixel_count =
        static_cast<std::uint64_t>(width) * height;

    unsigned char* destination = output.data();

    for (std::uint64_t i = 0; i < pixel_count; ++i) {
        if (pos >= size - 8) {
            error_message = "Unexpected end of QOI data";
            return false;
        }

        const unsigned char b1 = bytes[pos++];

        if (b1 == 0xFE) {
            if (pos + 3 > size - 8) return false;

            pixel.r = bytes[pos++];
            pixel.g = bytes[pos++];
            pixel.b = bytes[pos++];
        }
        else if (b1 == 0xFF) {
            if (pos + 4 > size - 8) return false;

            pixel.r = bytes[pos++];
            pixel.g = bytes[pos++];
            pixel.b = bytes[pos++];
            pixel.a = bytes[pos++];
        }
        else if ((b1 & 0xC0) == 0x00) {
            pixel = index[b1 & 0x3F];
        }
        else if ((b1 & 0xC0) == 0x40) {
            pixel.r = static_cast<unsigned char>(
                pixel.r + ((b1 >> 4) & 3) - 2
            );
            pixel.g = static_cast<unsigned char>(
                pixel.g + ((b1 >> 2) & 3) - 2
            );
            pixel.b = static_cast<unsigned char>(
                pixel.b + (b1 & 3) - 2
            );
        }
        else if ((b1 & 0xC0) == 0x80) {
            if (pos >= size - 8) return false;

            const unsigned char b2 = bytes[pos++];

            const int dg = (b1 & 0x3F) - 32;
            const int dr = ((b2 >> 4) & 0x0F) - 8 + dg;
            const int db = (b2 & 0x0F) - 8 + dg;

            pixel.r = static_cast<unsigned char>(pixel.r + dr);
            pixel.g = static_cast<unsigned char>(pixel.g + dg);
            pixel.b = static_cast<unsigned char>(pixel.b + db);
        }
        else {
            const unsigned int run = (b1 & 0x3F) + 1;

            if (i + run > pixel_count) {
                error_message = "Invalid QOI run";
                return false;
            }

            for (unsigned int j = 0; j < run; ++j) {
                const std::size_t offset =
                    static_cast<std::size_t>(i + j) * 4;

                destination[offset + 0] = pixel.r;
                destination[offset + 1] = pixel.g;
                destination[offset + 2] = pixel.b;
                destination[offset + 3] = pixel.a;
            }

            i += run - 1;
            continue;
        }

        const unsigned int hash =
            (pixel.r * 3 + pixel.g * 5 +
             pixel.b * 7 + pixel.a * 11) % 64;

        index[hash] = pixel;

        const std::size_t offset =
            static_cast<std::size_t>(i) * 4;

        destination[offset + 0] = pixel.r;
        destination[offset + 1] = pixel.g;
        destination[offset + 2] = pixel.b;
        destination[offset + 3] = pixel.a;
    }

    return true;
}

} // namespace

BufferedImage load_image(const std::string& path) {
    clear_error();

    std::vector<unsigned char> bytes;

    if (!load_file_bytes(path, bytes)) {
        return BufferedImage();
    }

    BufferedImage image;

    if (bytes.size() >= 4 &&
        bytes[0] == 'q' && bytes[1] == 'o' &&
        bytes[2] == 'i' && bytes[3] == 'f') {
        if (decode_qoi(bytes.data(), bytes.size(), image)) {
            return image;
        }

        return BufferedImage();
    }

    int width = 0;
    int height = 0;
    int channels = 0;

    unsigned char* decoded = stbi_load_from_memory(
        bytes.data(),
        static_cast<int>(bytes.size()),
        &width,
        &height,
        &channels,
        4
    );

    if (!decoded) {
        error_message = stbi_failure_reason()
            ? stbi_failure_reason()
            : "Unknown image decoding error";

        return BufferedImage();
    }

    if (width <= 0 || height <= 0 ||
        static_cast<std::uint64_t>(width) * height > MAX_IMAGE_PIXELS) {
        stbi_image_free(decoded);
        error_message = "Image dimensions exceed limits";
        return BufferedImage();
    }

    if (!image.create(
        static_cast<std::uint32_t>(width),
        static_cast<std::uint32_t>(height)
    )) {
        stbi_image_free(decoded);
        error_message = "Could not allocate image";
        return BufferedImage();
    }

    const std::size_t data_size =
        static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height) * 4;

    std::memcpy(image.data(), decoded, data_size);

    stbi_image_free(decoded);

    return image;
}

bool load_gif(
    const std::string& path,
    std::vector<AnimationFrame>& frames
) {
    clear_error();
    frames.clear();

    std::vector<unsigned char> bytes;

    if (!load_file_bytes(path, bytes)) {
        return false;
    }

    int width = 0;
    int height = 0;
    int frame_count = 0;
    int channels = 0;

    int* delays = nullptr;

    unsigned char* decoded = stbi_load_gif_from_memory(
        bytes.data(),
        static_cast<int>(bytes.size()),
        &delays,
        &width,
        &height,
        &frame_count,
        &channels,
        4
    );

    if (!decoded) {
        error_message = stbi_failure_reason()
            ? stbi_failure_reason()
            : "GIF decoding failed";
        return false;
    }

    if (width <= 0 || height <= 0 || frame_count <= 0 ||
        static_cast<std::uint64_t>(width) * height * frame_count >
            MAX_IMAGE_PIXELS) {
        stbi_image_free(decoded);
        std::free(delays);
        error_message = "GIF dimensions exceed limits";
        return false;
    }

    const std::size_t frame_size =
        static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height) * 4;

    try {
        frames.reserve(static_cast<std::size_t>(frame_count));

        for (int i = 0; i < frame_count; ++i) {
            AnimationFrame frame;

            if (!frame.image.create(
                static_cast<std::uint32_t>(width),
                static_cast<std::uint32_t>(height)
            )) {
                error_message = "Could not allocate GIF frame";
                frames.clear();
                stbi_image_free(decoded);
                std::free(delays);
                return false;
            }

            std::memcpy(
                frame.image.data(),
                decoded + frame_size * static_cast<std::size_t>(i),
                frame_size
            );

            frame.delay_ms = delays
                ? static_cast<unsigned int>(delays[i])
                : 100;

            frames.push_back(frame);
        }
    }
    catch (...) {
        frames.clear();
        error_message = "GIF frame allocation failed";
        stbi_image_free(decoded);
        std::free(delays);
        return false;
    }

    stbi_image_free(decoded);
    std::free(delays);

    return true;
}

std::string load_text(const std::string& path) {
    clear_error();

    fio::file file(path);

    if (!file.exists) {
        error_message = "File does not exist: " + path;
        return "";
    }

    std::string result = file.read();

    if (file.has_error()) {
        error_message = file.last_error();
        return "";
    }

    return result;
}

const std::string& last_error() {
    return error_message;
}

void clear_error() {
    error_message.clear();
}

}
