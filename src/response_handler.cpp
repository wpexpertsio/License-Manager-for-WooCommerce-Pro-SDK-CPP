#include "lmfwc/response_handler.hpp"

namespace lmfwc {

Json ResponseHandler::handle_body(const std::string& response_body, int http_code) {
  std::string body = response_body;
  if (body.find_first_not_of(" \t\r\n") == std::string::npos) {
    body = "{}";
  }

  Json decoded;
  try {
    decoded = Json::parse(body);
  } catch (const Json::parse_error&) {
    const std::string preview = body.size() > 100 ? body.substr(0, 100) : body;
    throw LicenseManagerException(
        "Invalid response from API (Status " + std::to_string(http_code) +
            "). Expected JSON, received: " + preview,
        "invalid_json",
        {},
        std::nullopt,
        http_code);
  }

  return handle_decoded(decoded, http_code);
}

Json ResponseHandler::handle_decoded(const Json& decoded, int http_code) {
  if (http_code < 200 || http_code >= 300) {
    std::string code;
    std::string message;
    extract_error_fields(decoded, code, message);
    throw LicenseManagerException(
        "API request failed with HTTP " + std::to_string(http_code) + ".",
        code.empty() ? "http_error" : code,
        message.empty() ? "Unknown HTTP error." : message,
        decoded,
        http_code);
  }

  if (decoded.is_object() && decoded.contains("success") && decoded["success"].is_boolean() &&
      decoded["success"].get<bool>() == false) {
    std::string inner_code = "api_error";
    std::string inner_message = "Unknown API error.";
    if (decoded.contains("data") && decoded["data"].is_object()) {
      const auto& data = decoded["data"];
      if (data.contains("code") && data["code"].is_string()) {
        inner_code = data["code"].get<std::string>();
      }
      if (data.contains("message") && data["message"].is_string()) {
        inner_message = data["message"].get<std::string>();
      }
    }
    throw LicenseManagerException(
        "API returned success=false.",
        inner_code,
        inner_message,
        decoded,
        http_code);
  }

  if (decoded.is_object() && decoded.contains("data")) {
    return decoded["data"];
  }

  return decoded;
}

void ResponseHandler::extract_error_fields(const Json& decoded, std::string& code, std::string& message) {
  if (!decoded.is_object()) {
    code = "http_error";
    message = "Unknown HTTP error.";
    return;
  }
  if (decoded.contains("code")) {
    if (decoded["code"].is_string()) {
      code = decoded["code"].get<std::string>();
    } else if (decoded["code"].is_number()) {
      code = std::to_string(decoded["code"].get<int>());
    }
  }
  if (decoded.contains("message") && decoded["message"].is_string()) {
    message = decoded["message"].get<std::string>();
  }
}

}  // namespace lmfwc
