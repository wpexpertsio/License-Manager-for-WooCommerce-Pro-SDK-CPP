#include "lmfwc/lmfwc.hpp"
#include <cstdlib>
#include <iostream>

int main() {
  try {
    lmfwc::ClientConfig config;
    config.store_url = std::getenv("LMW_STORE_URL") ? std::getenv("LMW_STORE_URL") : "http://licensemanager.local/";
    config.consumer_key = std::getenv("LMW_CONSUMER_KEY");
    config.consumer_secret = std::getenv("LMW_CONSUMER_SECRET");
    if (!config.consumer_key || !config.consumer_secret) {
      std::cerr << "Set LMW_CONSUMER_KEY and LMW_CONSUMER_SECRET\n";
      return 2;
    }
    lmfwc::LicenseManagerClient client(config);
    (void)client.licenses().list();
    std::cout << "OK: licenses.list()\n";
    if (const char* key = std::getenv("LMW_LICENSE_KEY")) {
      (void)client.licenses().validate(key);
      std::cout << "OK: licenses.validate()\n";
    }
    return 0;
  } catch (const lmfwc::LicenseManagerException& e) {
    std::cerr << "FAIL: " << e.what() << " HTTP=" << e.http_status_code() << "\n";
    return 1;
  }
}