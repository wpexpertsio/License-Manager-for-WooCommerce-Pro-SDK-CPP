#pragma once

#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>

namespace lmfwc {

/** Percent-encode for URL path segments (PHP rawurlencode semantics). */
inline std::string encode_path_component(const std::string& value) {
  std::ostringstream encoded;
  encoded << std::uppercase << std::hex;
  for (unsigned char c : value) {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded << c;
    } else {
      encoded << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(c);
    }
  }
  return encoded.str();
}

}  // namespace lmfwc
