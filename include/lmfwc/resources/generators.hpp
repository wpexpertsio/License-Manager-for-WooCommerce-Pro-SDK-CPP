#pragma once

#include "lmfwc/http_client.hpp"
#include "lmfwc/json.hpp"

#include <string>

namespace lmfwc {

class Generators {
 public:
  explicit Generators(HttpClient& http) : http_(http) {}

  Json list() { return http_.get("generators"); }

  Json get(int generator_id) { return http_.get("generators/" + std::to_string(generator_id)); }

  Json create(const Json& data) { return http_.post("generators", data); }

  Json update(int generator_id, const Json& data) {
    return http_.put("generators/" + std::to_string(generator_id), data);
  }

  Json remove(int generator_id) { return http_.del("generators/" + std::to_string(generator_id)); }

  Json generate(int generator_id, const Json& data) {
    return http_.post("generators/" + std::to_string(generator_id) + "/generate", data);
  }

 private:
  HttpClient& http_;
};

}  // namespace lmfwc
