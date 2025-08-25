#include "http.hpp"
#include <iomanip>
#include <string>

std::string uri_encode(const std::string &value) {
  std::ostringstream escaped;
  escaped.fill('0');
  escaped << std::hex;

  for (char c : value) {
    if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' ||
        c == '.' || c == '~') {
      escaped << c;
    } else {
      escaped << '%' << std::uppercase << std::setw(2)
              << int(static_cast<unsigned char>(c));
      escaped << std::nouppercase;
    }
  }

  return escaped.str();
}

std::string uri_decode(const std::string &value) {
  std::ostringstream decoded;
  size_t i = 0;

  while (i < value.length()) {
    if (value[i] == '%' && i + 2 < value.length()) {
      std::istringstream hex(value.substr(i + 1, 2));
      int ch;
      hex >> std::hex >> ch;
      decoded << static_cast<char>(ch);
      i += 3;
    } else if (value[i] == '+') {
      decoded << ' ';
      ++i;
    } else {
      decoded << value[i];
      ++i;
    }
  }

  return decoded.str();
}
