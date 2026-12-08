
#include "assetloader/assetloader.hpp"
#include "fileio/fio.hpp"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace assetloader {

namespace {

thread_local std::string g_lastError;

void SetError(const std::string& error)
{
    g_lastError = error;
}

std::uint16_t ReadU16(const std::string& data, std::size_t offset)
{
    return
        static_cast<std::uint16_t>(
            static_cast<unsigned char>(data[offset])
        ) |
        (static_cast<std::uint16_t>(
            static_cast<unsigned char>(data[offset + 1])
        ) << 8);
}

std::uint32_t ReadU32(const std::string& data, std::size_t offset)
{
    return
        static_cast<std::uint32_t>(
            static_cast<unsigned char>(data[offset])
        ) |
        (static_cast<std::uint32_t>(
            static_cast<unsigned char>(data[offset + 1])
        ) << 8) |
        (static_cast<std::uint32_t>(
            static_cast<unsigned char>(data[offset + 2])
        ) << 16) |
        (static_cast<std::uint32_t>(
            static_cast<unsigned char>(data[offset + 3])
        ) << 24);
}

std::int32_t ReadI32(const std::string& data, std::size_t offset)
{
    return static_cast<std::int32_t>(ReadU32(data, offset));
}

bool LoadBMP(const std::string& bytes, BufferedImage& output)
{
    if (bytes.size() < 54) {
        SetError("BMP file is too small.");
        return false;
    }

    if (bytes[0] != 'B' || bytes[1] != 'M') {
        SetError("Invalid BMP signature.");
        return false;
    }

    const std::uint32_t pixelOffset = ReadU32(bytes, 10);
    const std::uint32_t dibSize = ReadU32(bytes, 14);

    if (dibSize < 40 || bytes.size() < 14ULL + dibSize) {
        SetError("Unsupported or invalid BMP header.");
        return false;
    }

    const std::int32_t signedWidth = ReadI32(bytes, 18);
    const std::int32_t signedHeight = ReadI32(bytes, 22);

    const std::uint16_t planes = ReadU16(bytes, 26);
    const std::uint16_t bitsPerPixel = ReadU16(bytes, 28);
    const std::uint32_t compression = ReadU32(bytes, 30);

    if (signedWidth <= 0 || signedHeight == 0 ||
        signedHeight == std::numeric_limits<std::int32_t>::min()) {
        SetError("Invalid BMP dimensions.");
        return false;
    }

    if (planes != 1) {
        SetError("Invalid BMP plane count.");
        return false;
    }

    if (bitsPerPixel != 24 && bitsPerPixel != 32) {
        SetError("Only 24-bit and 32-bit BMP images are supported.");
        return false;
    }

    if (compression != 0) {
        SetError("Compressed BMP images are not supported.");
        return false;
    }

    const std::uint32_t width =
        static_cast<std::uint32_t>(signedWidth);

    const std::uint32_t height =
        static_cast<std::uint32_t>(
            signedHeight < 0 ? -signedHeight : signedHeight
        );

    const bool topDown = signedHeight < 0;
    const std::uint32_t bytesPerPixel = bitsPerPixel / 8;

    const std::uint64_t rowSize =
        ((static_cast<std::uint64_t>(width) * bytesPerPixel + 3) / 4) * 4;

    const std::uint64_t requiredSize =
        static_cast<std::uint64_t>(pixelOffset) +
        rowSize * height;

    if (requiredSize > bytes.size()) {
        SetError("BMP pixel data is incomplete.");
        return false;
    }

    if (!output.create(width, height)) {
        SetError("Could not allocate BufferedImage memory.");
        return false;
    }

    for (std::uint32_t fileY = 0; fileY < height; ++fileY) {
        const std::uint32_t imageY =
            topDown ? fileY : height - 1 - fileY;

        const std::size_t rowOffset =
            static_cast<std::size_t>(pixelOffset + rowSize * fileY);

        for (std::uint32_t x = 0; x < width; ++x) {
            const std::size_t source =
                rowOffset + static_cast<std::size_t>(x) * bytesPerPixel;

            Pixel pixel;

            // BMP stores color channels as BGR(A).
            pixel.b = static_cast<unsigned char>(bytes[source]);
            pixel.g = static_cast<unsigned char>(bytes[source + 1]);
            pixel.r = static_cast<unsigned char>(bytes[source + 2]);

            pixel.a = bitsPerPixel == 32
                ? static_cast<unsigned char>(bytes[source + 3])
                : 255;

            output.set_pixel(x, imageY, pixel);
        }
    }

    return true;
}

}

BufferedImage load_image(const std::string& path)
{
    clear_error();

    fio::file file(path);

    if (!file.exists) {
        SetError("Image file does not exist: " + path);
        return BufferedImage();
    }

    const std::string bytes = file.read();

    if (file.has_error()) {
        SetError(file.last_error());
        return BufferedImage();
    }

    BufferedImage image;

    if (!LoadBMP(bytes, image))
        return BufferedImage();

    return image;
}

std::string load_text(const std::string& path)
{
    clear_error();

    fio::file file(path);

    if (!file.exists) {
        SetError("Text file does not exist: " + path);
        return "";
    }

    const std::string result = file.read();

    if (file.has_error()) {
        SetError(file.last_error());
        return "";
    }

    return result;
}

const std::string& last_error()
{
    return g_lastError;
}

void clear_error()
{
    g_lastError.clear();
}

}
