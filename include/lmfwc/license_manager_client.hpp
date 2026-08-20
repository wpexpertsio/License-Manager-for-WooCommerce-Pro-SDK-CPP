#pragma once

#include "lmfwc/http_client.hpp"
#include "lmfwc/resources/applications.hpp"
#include "lmfwc/resources/customers.hpp"
#include "lmfwc/resources/generators.hpp"
#include "lmfwc/resources/licenses.hpp"
#include "lmfwc/resources/products.hpp"
#include "lmfwc/version.hpp"

#include <memory>
#include <stdexcept>
#include <string>

namespace lmfwc {

struct ClientConfig {
  std::string store_url;
  std::string consumer_key;
  std::string consumer_secret;
  std::string api_namespace{kDefaultApiNamespace};
  long timeout_seconds{30};
};

/** Main entry point — mirrors PHP LicenseManagerSDK\LicenseManagerClient. */
class LicenseManagerClient {
 public:
  explicit LicenseManagerClient(ClientConfig config) {
    if (config.store_url.empty()) {
      throw std::invalid_argument(R"(License Manager SDK: Missing required config key "store_url".)");
    }
    if (config.consumer_key.empty()) {
      throw std::invalid_argument(R"(License Manager SDK: Missing required config key "consumer_key".)");
    }
    if (config.consumer_secret.empty()) {
      throw std::invalid_argument(R"(License Manager SDK: Missing required config key "consumer_secret".)");
    }

    store_url_ = config.store_url;
    http_ = std::make_unique<HttpClient>(
        config.store_url,
        config.consumer_key,
        config.consumer_secret,
        config.api_namespace,
        config.timeout_seconds);

    licenses_ = std::make_unique<Licenses>(*http_);
    generators_ = std::make_unique<Generators>(*http_);
    products_ = std::make_unique<Products>(*http_);
    customers_ = std::make_unique<Customers>(*http_);
    applications_ = std::make_unique<Applications>(*http_);
  }

  const std::string& store_url() const { return store_url_; }
  HttpClient& http_client() { return *http_; }
  const HttpClient& http_client() const { return *http_; }

  Licenses& licenses() { return *licenses_; }
  Generators& generators() { return *generators_; }
  Products& products() { return *products_; }
  Customers& customers() { return *customers_; }
  Applications& applications() { return *applications_; }

 private:
  std::string store_url_;
  std::unique_ptr<HttpClient> http_;
  std::unique_ptr<Licenses> licenses_;
  std::unique_ptr<Generators> generators_;
  std::unique_ptr<Products> products_;
  std::unique_ptr<Customers> customers_;
  std::unique_ptr<Applications> applications_;
};

}  // namespace lmfwc
