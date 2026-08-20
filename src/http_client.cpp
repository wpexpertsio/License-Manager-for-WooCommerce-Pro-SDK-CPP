#include "lmfwc/http_client.hpp"

#include "lmfwc/encoding.hpp"
#include "lmfwc/exception.hpp"
#include "lmfwc/response_handler.hpp"
#include "lmfwc/version.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace lmfwc {

namespace {

struct CurlGlobal {
  CurlGlobal() { curl_global_init(CURL_GLOBAL_DEFAULT); }
  ~CurlGlobal() { curl_global_cleanup(); }
};

void ensure_curl_global() {
  static CurlGlobal global;
  (void)global;
}

size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userdata) {
  auto* out = static_cast<std::string*>(userdata);
  out->append(ptr, size * nmemb);
  return size * nmemb;
}

std::string trim_trailing_slash(std::string url) {
  while (!url.empty() && url.back() == '/') {
    url.pop_back();
  }
  return url;
}

std::string trim_slashes(std::string s) {
  while (!s.empty() && s.front() == '/') {
    s.erase(s.begin());
  }
  while (!s.empty() && s.back() == '/') {
    s.pop_back();
  }
  return s;
}

std::string url_encode_query(const std::string& value) {
  char* encoded = curl_easy_escape(nullptr, value.c_str(), static_cast<int>(value.size()));
  if (!encoded) {
    return encode_path_component(value);
  }
  std::string result(encoded);
  curl_free(encoded);
  return result;
}

std::string build_query_string(const std::map<std::string, std::string>& params) {
  std::ostringstream qs;
  bool first = true;
  for (const auto& kv : params) {
    if (!first) {
      qs << '&';
    }
    first = false;
    qs << url_encode_query(kv.first) << '=' << url_encode_query(kv.second);
  }
  return qs.str();
}

}  // namespace

HttpClient::HttpClient(
    std::string store_url,
    std::string consumer_key,
    std::string consumer_secret,
    std::string api_namespace,
    long timeout_seconds) {
  ensure_curl_global();
  store_url_ = trim_trailing_slash(std::move(store_url));
  consumer_key_ = std::move(consumer_key);
  consumer_secret_ = std::move(consumer_secret);
  api_namespace_ = trim_slashes(std::move(api_namespace));
  timeout_seconds_ = timeout_seconds;
}

std::string HttpClient::build_url(const std::string& endpoint, const std::map<std::string, std::string>& params) const {
  std::string path = endpoint;
  while (!path.empty() && path.front() == '/') {
    path.erase(path.begin());
  }

  std::map<std::string, std::string> merged{
      {"consumer_key", consumer_key_},
      {"consumer_secret", consumer_secret_},
  };
  for (const auto& kv : params) {
    merged[kv.first] = kv.second;
  }

  std::ostringstream url;
  url << store_url_ << "/wp-json/" << api_namespace_ << '/' << path;
  const std::string qs = build_query_string(merged);
  if (!qs.empty()) {
    url << '?' << qs;
  }
  return url.str();
}

Json HttpClient::get(const std::string& endpoint, const std::map<std::string, std::string>& params) {
  return request("GET", endpoint, params, nullptr);
}

Json HttpClient::post(const std::string& endpoint, const Json& body) {
  return request("POST", endpoint, {}, &body);
}

Json HttpClient::put(const std::string& endpoint, const Json& body) {
  return request("PUT", endpoint, {}, &body);
}

Json HttpClient::del(const std::string& endpoint) {
  return request("DELETE", endpoint, {}, nullptr);
}

Json HttpClient::request(
    const std::string& method,
    const std::string& endpoint,
    const std::map<std::string, std::string>& params,
    const Json* body) {
  const std::string url = build_url(endpoint, params);

  CURL* curl = curl_easy_init();
  if (!curl) {
    throw LicenseManagerException("Failed to initialize libcurl.", "curl_error");
  }

  std::string response_body;
  std::string request_body;
  struct curl_slist* headers = nullptr;
  headers = curl_slist_append(headers, "Accept: application/json");
  headers = curl_slist_append(headers, "Content-Type: application/json");

  try {
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout_seconds_);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    if (body != nullptr && (method == "POST" || method == "PUT") && !body->is_null()) {
      const bool empty_object = body->is_object() && body->empty();
      if (!empty_object) {
        request_body = body->dump();
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request_body.c_str());
      }
    }

    const CURLcode perform_result = curl_easy_perform(curl);
    if (perform_result != CURLE_OK) {
      throw LicenseManagerException(
          std::string("cURL Error: ") + curl_easy_strerror(perform_result),
          "curl_error");
    }

    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    return ResponseHandler::handle_body(response_body, static_cast<int>(http_code));
  } catch (...) {
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    throw;
  }
}

}  // namespace lmfwc
