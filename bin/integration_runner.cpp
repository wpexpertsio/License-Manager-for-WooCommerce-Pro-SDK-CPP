/**
 * Integration runner — tests all LMW C++ SDK endpoints (mirrors lmw-sdk-ruby/bin/integration_runner.rb).
 *
 * Required env: LMW_STORE_URL, LMW_CONSUMER_KEY, LMW_CONSUMER_SECRET
 * Optional: LMW_LICENSE_KEY, LMW_GENERATOR_ID, LMW_CUSTOMER_ID, LMW_APPLICATION_ID,
 *   LMW_ACTIVATION_TOKEN, LMW_PUBLIC_KEY, LMW_PUBLIC_DOMAIN, LMW_RUN_MUTATIONS=1,
 *   LMW_HTTP_TIMEOUT_SECONDS, LMW_POST_LICENSE_JSON, LMW_PUT_LICENSE_JSON,
 *   LMW_DELETE_LICENSE_KEY, LMW_POST_GENERATOR_JSON, LMW_PUT_GENERATOR_JSON,
 *   LMW_DELETE_GENERATOR_ID
 *
 * Run: call run-local-env.bat && build\Release\lmw_integration_runner.exe
 */

#include "lmfwc/lmfwc.hpp"

#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#endif

namespace {

struct Stats {
  int passed{0};
  int failed{0};
  int skipped{0};
};

std::optional<std::string> env_var(const char* name) {
  if (const char* v = std::getenv(name)) {
    std::string s(v);
    const auto start = s.find_first_not_of(" \t\r\n");
    const auto end = s.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) {
      return std::nullopt;
    }
    return s.substr(start, end - start + 1);
  }
  return std::nullopt;
}

bool truthy(const std::optional<std::string>& v) {
  if (!v) {
    return false;
  }
  const std::string& s = *v;
  return s == "1" || s == "true" || s == "TRUE" || s == "yes" || s == "YES";
}

std::string hostname() {
#ifdef _WIN32
  WSADATA wsa{};
  if (WSAStartup(MAKEWORD(2, 2), &wsa) == 0) {
    char name[256]{};
    if (gethostname(name, sizeof(name)) == 0) {
      WSACleanup();
      return name;
    }
    WSACleanup();
  }
#endif
  return "localhost";
}

std::optional<std::string> extract_activation_token(const lmfwc::Json& data) {
  if (!data.is_object()) {
    return std::nullopt;
  }
  for (const char* key : {"activationData", "activation_data"}) {
    if (data.contains(key) && data[key].is_object()) {
      const auto& ad = data[key];
      if (ad.contains("token") && ad["token"].is_string()) {
        const std::string t = ad["token"].get<std::string>();
        if (!t.empty()) {
          return t;
        }
      }
    }
  }
  if (data.contains("token") && data["token"].is_string()) {
    const std::string t = data["token"].get<std::string>();
    if (!t.empty()) {
      return t;
    }
  }
  return std::nullopt;
}

std::string normalize_application_download_path(const std::string& path) {
  std::string out = path;
  const std::string from = "/lmfwc/v2application/";
  const std::string to = "/lmfwc/v2/application/";
  const auto pos = out.find(from);
  if (pos != std::string::npos) {
    out.replace(pos, from.size(), to);
  }
  return out;
}

std::string path_from_url(const std::string& url) {
  const auto scheme = url.find("://");
  const auto start = scheme == std::string::npos ? 0 : scheme + 3;
  const auto path_start = url.find('/', start);
  if (path_start == std::string::npos) {
    return "/";
  }
  const auto query = url.find('?', path_start);
  return url.substr(path_start, query == std::string::npos ? std::string::npos : query - path_start);
}

std::optional<lmfwc::Json> parse_json_env(const char* name) {
  const auto raw = env_var(name);
  if (!raw) {
    return std::nullopt;
  }
  return lmfwc::Json::parse(*raw);
}

bool is_placeholder_key(const std::string& ck, const std::string& cs) {
  static const char* bad[] = {"ck_your_key", "cs_your_secret", "ck_CHANGE_ME", "cs_CHANGE_ME"};
  for (const char* b : bad) {
    if (ck == b || cs == b) {
      return true;
    }
  }
  return ck.find("CHANGE_ME") != std::string::npos || cs.find("CHANGE_ME") != std::string::npos;
}

void print_usage() {
  std::cerr
      << "Missing required environment variables:\n"
         "  LMW_STORE_URL, LMW_CONSUMER_KEY, LMW_CONSUMER_SECRET\n\n"
         "Optional:\n"
         "  LMW_LICENSE_KEY, LMW_GENERATOR_ID, LMW_CUSTOMER_ID, LMW_APPLICATION_ID\n"
         "  LMW_ACTIVATION_TOKEN, LMW_PUBLIC_KEY, LMW_PUBLIC_DOMAIN\n"
         "  LMW_RUN_MUTATIONS=1, LMW_HTTP_TIMEOUT_SECONDS\n"
         "  LMW_POST_LICENSE_JSON, LMW_PUT_LICENSE_JSON, LMW_DELETE_LICENSE_KEY\n"
         "  LMW_POST_GENERATOR_JSON, LMW_PUT_GENERATOR_JSON, LMW_DELETE_GENERATOR_ID\n";
}

void run_test(const std::string& name, Stats& stats, const std::function<void()>& fn) {
  std::cout << '[' << name << "] ";
  const auto start = std::chrono::steady_clock::now();
  try {
    fn();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    std::cout << "OK (" << ms << " ms)\n";
    ++stats.passed;
  } catch (const lmfwc::LicenseManagerException& e) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    std::cout << "FAIL (" << ms << " ms)\n";
    std::cout << "    LicenseManagerException: " << e.what() << '\n';
    if (!e.api_error_code().empty()) {
      std::cout << "    ApiErrorCode: " << e.api_error_code() << '\n';
    }
    if (!e.api_error_message().empty()) {
      std::cout << "    ApiErrorMessage: " << e.api_error_message() << '\n';
    }
    if (e.http_status_code() > 0) {
      std::cout << "    HttpStatusCode: " << e.http_status_code() << '\n';
    }
    ++stats.failed;
  } catch (const std::exception& e) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    std::cout << "FAIL (" << ms << " ms)\n";
    std::cout << "    " << e.what() << '\n';
    ++stats.failed;
  }
}

void run_skip_404(const std::string& name, Stats& stats, const std::string& hint,
                  const std::function<void()>& fn) {
  std::cout << '[' << name << "] ";
  const auto start = std::chrono::steady_clock::now();
  try {
    fn();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    std::cout << "OK (" << ms << " ms)\n";
    ++stats.passed;
  } catch (const lmfwc::LicenseManagerException& e) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    if (e.http_status_code() == 404) {
      std::cout << "SKIP (" << ms << " ms) — HTTP 404.\n";
      std::cout << "    " << hint << '\n';
      ++stats.skipped;
      return;
    }
    std::cout << "FAIL (" << ms << " ms)\n";
    std::cout << "    " << e.what() << '\n';
    ++stats.failed;
  } catch (const std::exception& e) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start)
                        .count();
    std::cout << "FAIL (" << ms << " ms)\n";
    std::cout << "    " << e.what() << '\n';
    ++stats.failed;
  }
}

}  // namespace

int main() {
  const auto store = env_var("LMW_STORE_URL");
  const auto ck = env_var("LMW_CONSUMER_KEY");
  const auto cs = env_var("LMW_CONSUMER_SECRET");

  if (!store || !ck || !cs) {
    print_usage();
    return 2;
  }

  if (is_placeholder_key(*ck, *cs)) {
    std::cerr << "ERROR: LMW_CONSUMER_KEY / LMW_CONSUMER_SECRET are placeholders.\n"
                 "Edit run-local-env.bat with real WooCommerce REST API keys.\n";
    return 2;
  }

  const auto license_key = env_var("LMW_LICENSE_KEY");
  const auto gen_id_str = env_var("LMW_GENERATOR_ID");
  const auto customer_id_str = env_var("LMW_CUSTOMER_ID");
  const auto app_id_str = env_var("LMW_APPLICATION_ID");
  auto runtime_token = env_var("LMW_ACTIVATION_TOKEN");
  const auto public_key = env_var("LMW_PUBLIC_KEY");
  const auto public_domain = env_var("LMW_PUBLIC_DOMAIN").value_or(hostname());
  const bool run_mutations = truthy(env_var("LMW_RUN_MUTATIONS"));

  long timeout = 30;
  if (const auto t = env_var("LMW_HTTP_TIMEOUT_SECONDS")) {
    timeout = std::stol(*t);
    if (timeout < 1) {
      timeout = 30;
    }
  }

  lmfwc::ClientConfig config;
  config.store_url = *store;
  config.consumer_key = *ck;
  config.consumer_secret = *cs;
  config.timeout_seconds = timeout;
  lmfwc::LicenseManagerClient client(config);
  lmfwc::LicenseManagerPublicClient public_client(*store, timeout);

  Stats stats;

  std::cout << "Store: " << *store << '\n';
  std::cout << "Mutations: " << (run_mutations ? "true" : "false") << '\n';
  std::cout << "Http timeout: " << timeout << " s\n";
  std::cout << "--- v2 (WooCommerce query-string auth) ---\n";

  run_test("GET v2/licenses", stats, [&] { (void)client.licenses().list(); });

  if (license_key) {
    run_test("GET v2/licenses/{license_key}", stats,
             [&] { (void)client.licenses().get(*license_key); });
    run_test("GET v2/licenses/validate/{license_key}", stats,
             [&] { (void)client.licenses().validate(*license_key); });
    if (run_mutations) {
      run_test("GET v2/licenses/activate/{license_key}", stats, [&] {
        const lmfwc::Json result = client.licenses().activate(*license_key);
        if (auto t = extract_activation_token(result)) {
          runtime_token = t;
        }
      });
    }
  } else {
    std::cout << "[skip] license routes need LMW_LICENSE_KEY\n";
  }

  if (run_mutations) {
    if (auto body = parse_json_env("LMW_POST_LICENSE_JSON")) {
      run_test("POST v2/licenses", stats, [&] { (void)client.licenses().create(*body); });
    } else {
      std::cout << "[skip] POST v2/licenses — set LMW_POST_LICENSE_JSON\n";
    }

    if (license_key) {
      if (auto put_body = parse_json_env("LMW_PUT_LICENSE_JSON")) {
        run_test("PUT v2/licenses/{license_key}", stats, [&] {
          (void)client.licenses().update(*license_key, *put_body);
        });
      } else {
        std::cout << "[skip] PUT v2/licenses — set LMW_PUT_LICENSE_JSON\n";
      }
    }

    if (const auto del_key = env_var("LMW_DELETE_LICENSE_KEY")) {
      run_test("DELETE v2/licenses/{license_key}", stats,
               [&] { (void)client.licenses().remove(*del_key); });
    } else {
      std::cout << "[skip] DELETE v2/licenses — set LMW_DELETE_LICENSE_KEY (disposable key)\n";
    }
  }

  run_test("GET v2/generators", stats, [&] { (void)client.generators().list(); });

  if (gen_id_str) {
    const int gen_id = std::stoi(*gen_id_str);
    if (gen_id > 0) {
      run_test("GET v2/generators/{id}", stats, [&] { (void)client.generators().get(gen_id); });

      if (run_mutations) {
        run_test("POST v2/generators/{id}/generate", stats, [&] {
          (void)client.generators().generate(gen_id, lmfwc::Json{{"amount", 1}, {"save", false}});
        });

        if (auto gbody = parse_json_env("LMW_POST_GENERATOR_JSON")) {
          run_test("POST v2/generators", stats, [&] { (void)client.generators().create(*gbody); });
        } else {
          std::cout << "[skip] POST v2/generators — set LMW_POST_GENERATOR_JSON\n";
        }

        if (auto put_gen = parse_json_env("LMW_PUT_GENERATOR_JSON")) {
          run_test("PUT v2/generators/{id}", stats, [&] {
            (void)client.generators().update(gen_id, *put_gen);
          });
        } else {
          std::cout << "[skip] PUT v2/generators/{id} — set LMW_PUT_GENERATOR_JSON\n";
        }

        if (const auto del_gen = env_var("LMW_DELETE_GENERATOR_ID")) {
          const int del_id = std::stoi(*del_gen);
          if (del_id > 0) {
            run_test("DELETE v2/generators/{id}", stats,
                     [&] { (void)client.generators().remove(del_id); });
          }
        } else {
          std::cout << "[skip] DELETE v2/generators/{id} — set LMW_DELETE_GENERATOR_ID\n";
        }
      }
    }
  } else {
    std::cout << "[skip] generator routes need LMW_GENERATOR_ID\n";
  }

  if (customer_id_str) {
    const int customer_id = std::stoi(*customer_id_str);
    if (customer_id > 0) {
      run_test("GET v2/customers/{customer_id}/licenses", stats,
               [&] { (void)client.customers().get_licenses(customer_id); });
    }
  } else {
    std::cout << "[skip] GET v2/customers/{id}/licenses needs LMW_CUSTOMER_ID\n";
  }

  if (license_key) {
    run_skip_404("GET v2/products/update/{license_key}", stats,
                 "404 = no update package configured.",
                 [&] { (void)client.products().update(*license_key); });

    run_skip_404("GET v2/products/download/latest/{license_key}", stats,
                 "404 = no download package (URL built OK).",
                 [&] { (void)client.products().download_url(*license_key); });
  }

  if (run_mutations && license_key) {
    run_test("POST v2/products/ping", stats, [&] {
      (void)client.products().ping(lmfwc::Json{
          {"license_key", *license_key},
          {"product_name", "IntegrationRunner"},
          {"host", hostname()},
      });
    });
  }

  if (app_id_str) {
    const int app_id = std::stoi(*app_id_str);
    if (app_id > 0) {
      run_test("GET v2/application/{application_id}", stats,
               [&] { (void)client.applications().get(app_id); });

      if (runtime_token) {
        run_test("GET v2/application/download/{activation_token}", stats, [&] {
          const std::string token = *runtime_token;
          const std::string sdk_url = client.applications().download_url(app_id, token);
          const std::map<std::string, std::string> params{{"activation_token", token}};
          const lmfwc::Json info = client.applications().get(app_id, params);
          std::string api_url;
          if (info.is_object()) {
            if (info.contains("download_url") && info["download_url"].is_string()) {
              api_url = info["download_url"].get<std::string>();
            } else if (info.contains("downloadUrl") && info["downloadUrl"].is_string()) {
              api_url = info["downloadUrl"].get<std::string>();
            }
          }
          if (api_url.empty()) {
            throw lmfwc::LicenseManagerException(
                "No download_url in application response.",
                "missing_download_url",
                {},
                std::nullopt,
                404);
          }
          const std::string suffix = "/application/download/" + token;
          const std::string sdk_path = normalize_application_download_path(path_from_url(sdk_url));
          const std::string api_path = normalize_application_download_path(path_from_url(api_url));
          if (sdk_path.size() < suffix.size() ||
              sdk_path.compare(sdk_path.size() - suffix.size(), suffix.size(), suffix) != 0 ||
              api_path.size() < suffix.size() ||
              api_path.compare(api_path.size() - suffix.size(), suffix.size(), suffix) != 0) {
            throw std::runtime_error("download_url path mismatch");
          }
        });
      } else {
        std::cout << "[skip] GET v2/application/download — need token (activate or LMW_ACTIVATION_TOKEN)\n";
        ++stats.skipped;
      }
    }
  } else {
    std::cout << "[skip] GET v2/application/{id} needs LMW_APPLICATION_ID\n";
  }

  if (run_mutations && license_key) {
    run_test("GET v2/licenses/deactivate/{license_key}", stats,
             [&] { (void)client.licenses().deactivate(*license_key); });
  }

  std::cout << "--- v1 public (lmfwc/v1/public/*) ---\n";

  if (!license_key) {
    std::cout << "[skip] v1/public/* needs LMW_LICENSE_KEY\n";
  } else if (!public_key) {
    std::cout << "[skip] v1/public/* needs LMW_PUBLIC_KEY\n";
    ++stats.skipped;
  } else {
    const lmfwc::Json core{{"public_key", *public_key},
                           {"license_key", *license_key},
                           {"domain", public_domain}};

    run_test("POST v1/public/validate", stats, [&] { (void)public_client.validate(core); });

    if (run_mutations) {
      run_test("POST v1/public/activate", stats, [&] { (void)public_client.activate(core); });
      run_test("POST v1/public/deactivate", stats, [&] { (void)public_client.deactivate(core); });

      if (runtime_token) {
        auto reactivate_body = core;
        reactivate_body["token"] = *runtime_token;
        run_test("POST v1/public/reactivate", stats,
                 [&] { (void)public_client.reactivate(reactivate_body); });
      } else {
        std::cout << "[skip] POST v1/public/reactivate — need activation token\n";
        ++stats.skipped;
      }

      auto installed_body = core;
      installed_body["product_name"] = "IntegrationRunner";
      run_test("POST v1/public/installed", stats,
               [&] { (void)public_client.installed(installed_body); });
    } else {
      std::cout << "[info] Set LMW_RUN_MUTATIONS=1 for public activate/deactivate/reactivate/installed\n";
    }
  }

  std::cout << "---\n";
  std::cout << "Passed: " << stats.passed << ", Failed: " << stats.failed
            << ", Skipped: " << stats.skipped << '\n';
  return stats.failed > 0 ? 1 : 0;
}
