#pragma once

#include "exception.hpp"
#include "json.hpp"

#include <string>

namespace lmfwc {

class ResponseHandler {
 public:
  static Json handle_body(const std::string& response_body, int http_code);
  static Json handle_decoded(const Json& decoded, int http_code);

 private:
  static void extract_error_fields(const Json& decoded, std::string& code, std::string& message);
};

}  // namespace lmfwc
