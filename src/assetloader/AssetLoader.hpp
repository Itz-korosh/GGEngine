
#pragma once

#include <string>

#include "assetloader/BufferedImage.hpp"

namespace assetloader {

BufferedImage load_image(const std::string& path);
std::string load_text(const std::string& path);

const std::string& last_error();
void clear_error();

}
