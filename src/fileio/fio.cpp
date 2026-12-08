
#include "fio.hpp"

#include <fstream>
#include <filesystem>
#include <sstream>

namespace fio {

file::file(const std::string& file_path)
    : path(file_path), exists(false) {
    exists = std::filesystem::exists(path);
}

file::~file() {
    close();
}

void file::set_error(const std::string& message) {
    error = message;
}

bool file::create() {
    clear_error();

    if (std::filesystem::exists(path)) {
        exists = true;
        set_error("File already exists.");
        return false;
    }

    std::ofstream output(path, std::ios::binary);

    if (!output) {
        set_error("Could not create file.");
        return false;
    }

    output.close();
    exists = std::filesystem::exists(path);

    return exists;
}

std::string file::read() {
    clear_error();

    std::ifstream input(path, std::ios::binary);

    if (!input) {
        set_error("Could not open file for reading.");
        return "";
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();

    if (input.bad()) {
        set_error("Error while reading file.");
        return "";
    }

    return buffer.str();
}

bool file::write(const std::string& content) {
    clear_error();

    std::ofstream output(
        path,
        std::ios::binary | std::ios::trunc
    );

    if (!output) {
        set_error("Could not open file for writing.");
        return false;
    }

    output.write(content.data(),
                 static_cast<std::streamsize>(content.size()));

    if (!output) {
        set_error("Error while writing file.");
        return false;
    }

    exists = true;
    return true;
}

bool file::append(const std::string& content) {
    clear_error();

    std::ofstream output(
        path,
        std::ios::binary | std::ios::app
    );

    if (!output) {
        set_error("Could not open file for appending.");
        return false;
    }

    output.write(content.data(),
                 static_cast<std::streamsize>(content.size()));

    if (!output) {
        set_error("Error while appending to file.");
        return false;
    }

    exists = true;
    return true;
}

std::size_t file::size() const {
    std::error_code ec;

    const auto result = std::filesystem::file_size(path, ec);

    if (ec) {
        return 0;
    }

    return static_cast<std::size_t>(result);
}

bool file::is_open() const {
    return false;
}

void file::close() {
    // FIO opens and closes streams inside each operation.
}

bool file::has_error() const {
    return !error.empty();
}

std::string file::last_error() const {
    return error;
}

void file::clear_error() {
    error.clear();
}

}
