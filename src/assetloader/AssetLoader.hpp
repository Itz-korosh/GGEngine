
#pragma once

#include <string>
#include <vector>

#include "assetloader/BufferedImage.hpp"

namespace assetloader {

struct AnimationFrame {
    BufferedImage image;
    unsigned int delay_ms = 0;
};

BufferedImage load_image(const std::string& path);

bool load_gif(
    const std::string& path,
    std::vector<AnimationFrame>& frames
);

std::string load_text(const std::string& path);

const std::string& last_error();
void clear_error();

}
