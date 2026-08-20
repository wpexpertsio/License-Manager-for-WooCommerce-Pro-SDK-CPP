#pragma once

#include "lmfwc/encoding.hpp"
#include "lmfwc/http_client.hpp"
#include "lmfwc/json.hpp"

#include <string>

namespace lmfwc {

class Products {
 public:
  explicit Products(HttpClient& http) : http_(http) {}

  Json ping(const Json& data) { return http_.post("products/ping", data); }

  Json update(const std::string& license_key) {
    return http_.get("products/update/" + encode_path_component(license_key));
  }

  std::string download_url(const std::string& license_key) {
    return http_.build_url("products/download/latest/" + encode_path_component(license_key));
  }

 private:
  HttpClient& http_;
};

}  // namespace lmfwc
