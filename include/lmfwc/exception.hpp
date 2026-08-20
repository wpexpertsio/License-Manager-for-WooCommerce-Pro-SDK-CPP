#pragma once

#include "json.hpp"

#include <optional>
#include <stdexcept>
#include <string>

namespace lmfwc {

class LicenseManagerException : public std::runtime_error {
 public:
  LicenseManagerException(
      const std::string& message,
      std::string api_error_code = {},
      std::string api_error_message = {},
      std::optional<Json> response_data = std::nullopt,
      int http_status_code = 0)
      : std::runtime_error(message),
        api_error_code_(std::move(api_error_code)),
        api_error_message_(std::move(api_error_message)),
        response_data_(std::move(response_data)),
        http_status_code_(http_status_code) {}

  const std::string& api_error_code() const { return api_error_code_; }
  const std::string& api_error_message() const { return api_error_message_; }
  const std::optional<Json>& response_data() const { return response_data_; }
  int http_status_code() const { return http_status_code_; }

 private:
  std::string api_error_code_;
  std::string api_error_message_;
  std::optional<Json> response_data_;
  int http_status_code_{0};
};

}  // namespace lmfwc
