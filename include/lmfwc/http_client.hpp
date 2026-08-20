#pragma once

#include "json.hpp"
#include "version.hpp"

#include <map>
#include <string>

namespace lmfwc {

class HttpClient {
 public:
  HttpClient(
      std::string store_url,
      std::string consumer_key,
      std::string consumer_secret,
      std::string api_namespace = kDefaultApiNamespace,
      long timeout_seconds = 30);

  std::string build_url(const std::string& endpoint, const std::map<std::string, std::string>& params = {}) const;

  Json get(const std::string& endpoint, const std::map<std::string, std::string>& params = {});
  Json post(const std::string& endpoint, const Json& body = Json::object());
  Json put(const std::string& endpoint, const Json& body = Json::object());
  Json del(const std::string& endpoint);

 private:
  Json request(const std::string& method, const std::string& endpoint,
                 const std::map<std::string, std::string>& params, const Json* body);

  std::string store_url_;
  std::string consumer_key_;
  std::string consumer_secret_;
  std::string api_namespace_;
  long timeout_seconds_;
};

}  // namespace lmfwc
