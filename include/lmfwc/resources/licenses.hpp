#pragma once

#include "lmfwc/encoding.hpp"
#include "lmfwc/http_client.hpp"
#include "lmfwc/json.hpp"

#include <map>
#include <string>

namespace lmfwc {

class Licenses {
 public:
  explicit Licenses(HttpClient& http) : http_(http) {}

  Json list(const std::map<std::string, std::string>& params = {}) {
    return http_.get("licenses", params);
  }

  Json get(const std::string& license_key) {
    return http_.get("licenses/" + encode_path_component(license_key));
  }

  Json create(const Json& data) { return http_.post("licenses", data); }

  Json update(const std::string& license_key, const Json& data) {
    return http_.put("licenses/" + encode_path_component(license_key), data);
  }

  Json remove(const std::string& license_key) {
    return http_.del("licenses/" + encode_path_component(license_key));
  }

  Json activate(const std::string& license_key, const std::map<std::string, std::string>& params = {}) {
    return http_.get("licenses/activate/" + encode_path_component(license_key), params);
  }

  Json deactivate(const std::string& license_key, const std::map<std::string, std::string>& params = {}) {
    return http_.get("licenses/deactivate/" + encode_path_component(license_key), params);
  }

  Json reactivate(const std::string& license_key, const std::map<std::string, std::string>& params = {}) {
    return http_.get("licenses/activate/" + encode_path_component(license_key), params);
  }

  Json validate(const std::string& license_key) {
    return http_.get("licenses/validate/" + encode_path_component(license_key));
  }

 private:
  HttpClient& http_;
};

}  // namespace lmfwc
