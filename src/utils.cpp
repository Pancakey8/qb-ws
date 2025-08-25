#include "utils.hpp"
#include <fstream>
#include <sstream>
#include <string>

std::string base64_encode(const unsigned char *data, size_t data_size) {
  const char base64[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string encode;
  encode.reserve(4 * (data_size + 2) / 3);

  size_t i = 0;
  for (; i + 2 < data_size; i += 3) {
    encode.push_back(base64[data[i] >> 2]);
    encode.push_back(base64[((data[i] & 0x03) << 4) | (data[i + 1] >> 4)]);
    encode.push_back(base64[((data[i + 1] & 0x0F) << 2) | (data[i + 2] >> 6)]);
    encode.push_back(base64[data[i + 2] & 0x3F]);
  }

  if (i < data_size) {
    encode.push_back(base64[data[i] >> 2]);
    if (i + 1 < data_size) {
      encode.push_back(base64[((data[i] & 0x03) << 4) | (data[i + 1] >> 4)]);
      encode.push_back(base64[(data[i + 1] & 0x0F) << 2]);
      encode.push_back('=');
    } else {
      encode.push_back(base64[(data[i] & 0x03) << 4]);
      encode.push_back('=');
      encode.push_back('=');
    }
  }

  return encode;
}

std::string random_string(size_t length) {
  std::string cset =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-";
  std::string out{};
  out.reserve(length);
  for (size_t i = 0; i < length; ++i) {
    out.push_back(cset[rand() % cset.length()]);
  }
  return out;
}

std::string read_file(const std::string &path) {
  std::ifstream fs(path);
  std::ostringstream sstr;
  sstr << fs.rdbuf();
  fs.close();
  return sstr.str();
}
