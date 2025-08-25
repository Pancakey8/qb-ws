#pragma once
#include <string>

std::string base64_encode(const unsigned char *data, size_t data_size);

std::string random_string(size_t length);

std::string read_file(const std::string &path);
