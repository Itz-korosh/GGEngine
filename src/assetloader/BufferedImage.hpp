
#pragma once

#include <cstdint>
#include <vector>

namespace assetloader {

struct Pixel {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
};

class BufferedImage {
public:
    BufferedImage() = default;
    BufferedImage(std::uint32_t width, std::uint32_t height);

    bool create(std::uint32_t width, std::uint32_t height);
    void clear(const Pixel& color = Pixel());

    bool empty() const;

    std::uint32_t width() const;
    std::uint32_t height() const;

    std::uint8_t* data();
    const std::uint8_t* data() const;

    std::size_t byte_size() const;

    bool get_pixel(
        std::uint32_t x,
        std::uint32_t y,
        Pixel& output
    ) const;

    bool set_pixel(
        std::uint32_t x,
        std::uint32_t y,
        const Pixel& pixel
    );

private:
    std::uint32_t m_width = 0;
    std::uint32_t m_height = 0;

    // RGBA pixel data.
    std::vector<std::uint8_t> m_pixels;
};

}
