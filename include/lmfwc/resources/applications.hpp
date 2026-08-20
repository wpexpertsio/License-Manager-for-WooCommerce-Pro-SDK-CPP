#pragma once

#include "lmfwc/encoding.hpp"
#include "lmfwc/http_client.hpp"
#include "lmfwc/json.hpp"

#include <map>
#include <string>

namespace lmfwc {

class Applications {
 public:
  explicit Applications(HttpClient& http) : http_(http) {}

  Json get(int application_id, const std::map<std::string, std::string>& params = {}) {
    return http_.get("application/" + std::to_string(application_id), params);
  }

  /** Plugin route: GET /application/download/{activation_token} */
  std::string download_url(int /*application_id*/, const std::string& access_token) {
    return http_.build_url("application/download/" + encode_path_component(access_token));
  }

 private:
  HttpClient& http_;
};

}  // namespace lmfwc
