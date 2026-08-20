#pragma once

#include "lmfwc/json.hpp"

#include <string>

namespace lmfwc {

/** Client for lmfwc/v1/public/* (no WooCommerce query-string auth). */
class LicenseManagerPublicClient {
 public:
  explicit LicenseManagerPublicClient(std::string store_url, long timeout_seconds = 30);

  Json activate(const Json& body);
  Json reactivate(const Json& body);
  Json deactivate(const Json& body);
  Json validate(const Json& body);
  Json installed(const Json& body);

  std::string build_url(const std::string& path) const;

 private:
  Json post(const std::string& path, const Json& body);

  std::string store_url_;
  long timeout_seconds_;
};

}  // namespace lmfwc
