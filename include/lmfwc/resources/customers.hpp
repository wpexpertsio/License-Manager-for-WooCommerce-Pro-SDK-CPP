#pragma once

#include "lmfwc/http_client.hpp"
#include "lmfwc/json.hpp"

namespace lmfwc {

class Customers {
 public:
  explicit Customers(HttpClient& http) : http_(http) {}

  Json get_licenses(int customer_id) {
    return http_.get("customers/" + std::to_string(customer_id) + "/licenses");
  }

 private:
  HttpClient& http_;
};

}  // namespace lmfwc
