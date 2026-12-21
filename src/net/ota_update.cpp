#include "ota_update.h"

#include <ArduinoOTA.h>
#include <WiFi.h>

#include "app_config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define HAS_SECRETS 1
#endif

namespace ota {
namespace {

const char* password() {
#ifdef HAS_SECRETS
  return secrets::kOtaPassword;
#else
  return "";
#endif
}

}  // namespace

void handle(const Hooks& hooks) {
  static bool started = false;
  if (password()[0] == '\0') return;
  if (!started) {
    if (WiFi.status() != WL_CONNECTED) return;
    ArduinoOTA.setHostname(config::kOtaHostname);
    ArduinoOTA.setPassword(password());
    ArduinoOTA.onStart(hooks.onStart);
    ArduinoOTA.onProgress([hooks](unsigned int done, unsigned int total) {
      hooks.onProgress(total > 0 ? static_cast<uint8_t>(100ULL * done / total) : 0);
    });
    ArduinoOTA.onEnd([hooks] { hooks.onFinish(true); });
    ArduinoOTA.onError([hooks](ota_error_t) { hooks.onFinish(false); });
    ArduinoOTA.begin();
    started = true;
  }
  ArduinoOTA.handle();
}

}  // namespace ota
