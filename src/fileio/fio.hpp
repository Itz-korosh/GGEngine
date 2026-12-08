
#ifndef GGENGINE_FIO_HPP
#define GGENGINE_FIO_HPP

#include <string>
#include <cstddef>

namespace fio {

class file {
private:
    std::string path;
    std::string error;

    void set_error(const std::string& message);

public:
    bool exists;

    explicit file(const std::string& file_path);
    ~file();

    file(const file&) = delete;
    file& operator=(const file&) = delete;

    bool create();
    std::string read();

    bool write(const std::string& content);
    bool append(const std::string& content);

    std::size_t size() const;

    bool is_open() const;
    void close();

    bool has_error() const;
    std::string last_error() const;
    void clear_error();
};

}

#endif
