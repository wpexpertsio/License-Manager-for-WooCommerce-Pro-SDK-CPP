#include "lmfwc/license_manager_public_client.hpp"

#include "lmfwc/exception.hpp"
#include "lmfwc/response_handler.hpp"

#include <curl/curl.h>

#include <sstream>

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

}  // namespace

LicenseManagerPublicClient::LicenseManagerPublicClient(std::string store_url, long timeout_seconds) {
  ensure_curl_global();
  store_url_ = trim_trailing_slash(std::move(store_url));
  timeout_seconds_ = timeout_seconds;
}

std::string LicenseManagerPublicClient::build_url(const std::string& path) const {
  std::string p = path;
  while (!p.empty() && p.front() == '/') {
    p.erase(p.begin());
  }
  return store_url_ + "/wp-json/lmfwc/v1/" + p;
}

Json LicenseManagerPublicClient::activate(const Json& body) { return post("public/activate", body); }
Json LicenseManagerPublicClient::reactivate(const Json& body) { return post("public/reactivate", body); }
Json LicenseManagerPublicClient::deactivate(const Json& body) { return post("public/deactivate", body); }
Json LicenseManagerPublicClient::validate(const Json& body) { return post("public/validate", body); }
Json LicenseManagerPublicClient::installed(const Json& body) { return post("public/installed", body); }

Json LicenseManagerPublicClient::post(const std::string& path, const Json& body) {
  const std::string url = build_url(path);
  const std::string payload = body.dump();

  CURL* curl = curl_easy_init();
  if (!curl) {
    throw LicenseManagerException("Failed to initialize libcurl.", "curl_error");
  }

  std::string response_body;
  struct curl_slist* headers = nullptr;
  headers = curl_slist_append(headers, "Accept: application/json");
  headers = curl_slist_append(headers, "Content-Type: application/json");

  try {
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout_seconds_);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    const CURLcode result = curl_easy_perform(curl);
    if (result != CURLE_OK) {
      throw LicenseManagerException(
          std::string("cURL Error: ") + curl_easy_strerror(result),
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
