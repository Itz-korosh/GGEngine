
#include "assetloader/BufferedImage.hpp"

#include <limits>

namespace assetloader {

BufferedImage::BufferedImage(
    std::uint32_t width,
    std::uint32_t height
) {
    create(width, height);
}

bool BufferedImage::create(
    std::uint32_t width,
    std::uint32_t height
) {
    if (width == 0 || height == 0)
        return false;

    const std::uint64_t pixelCount =
        static_cast<std::uint64_t>(width) * height;

    if (pixelCount > std::numeric_limits<std::size_t>::max() / 4)
        return false;

    try {
        m_pixels.assign(
            static_cast<std::size_t>(pixelCount * 4),
            0
        );
    }
    catch (...) {
        return false;
    }

    m_width = width;
    m_height = height;

    return true;
}

void BufferedImage::clear(const Pixel& color)
{
    for (std::size_t i = 0; i < m_pixels.size(); i += 4) {
        m_pixels[i]     = color.r;
        m_pixels[i + 1] = color.g;
        m_pixels[i + 2] = color.b;
        m_pixels[i + 3] = color.a;
    }
}

bool BufferedImage::empty() const
{
    return m_pixels.empty();
}

std::uint32_t BufferedImage::width() const
{
    return m_width;
}

std::uint32_t BufferedImage::height() const
{
    return m_height;
}

std::uint8_t* BufferedImage::data()
{
    return m_pixels.empty() ? nullptr : m_pixels.data();
}

const std::uint8_t* BufferedImage::data() const
{
    return m_pixels.empty() ? nullptr : m_pixels.data();
}

std::size_t BufferedImage::byte_size() const
{
    return m_pixels.size();
}

bool BufferedImage::get_pixel(
    std::uint32_t x,
    std::uint32_t y,
    Pixel& output
) const {
    if (x >= m_width || y >= m_height || empty())
        return false;

    const std::size_t index =
        (static_cast<std::size_t>(y) * m_width + x) * 4;

    output.r = m_pixels[index];
    output.g = m_pixels[index + 1];
    output.b = m_pixels[index + 2];
    output.a = m_pixels[index + 3];

    return true;
}

bool BufferedImage::set_pixel(
    std::uint32_t x,
    std::uint32_t y,
    const Pixel& pixel
) {
    if (x >= m_width || y >= m_height || empty())
        return false;

    const std::size_t index =
        (static_cast<std::size_t>(y) * m_width + x) * 4;

    m_pixels[index]     = pixel.r;
    m_pixels[index + 1] = pixel.g;
    m_pixels[index + 2] = pixel.b;
    m_pixels[index + 3] = pixel.a;

    return true;
}

}
