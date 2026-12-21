#include "http_client.h"

#include <algorithm>

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

namespace http {
namespace {

constexpr uint32_t kTimeoutMs = 10000;
constexpr size_t kMaxBodyBytes = 96 * 1024;  // feeds grandes (g1 ~460 KB) são lidos só no começo
constexpr char kUserAgent[] = "Mozilla/5.0 (ESP32-S3) desk-dashboard";

// Destino da resposta que aceita até o limite; ao recusar bytes, o HTTPClient para de ler
class CappedSink : public Stream {
 public:
  CappedSink(String& target, size_t limit) : target_(target), limit_(limit) {}

  size_t write(const uint8_t* data, size_t size) override {
    const size_t accepted = std::min(size, limit_ - target_.length());
    target_.concat(reinterpret_cast<const char*>(data), accepted);
    truncated_ |= accepted < size;
    return accepted;
  }
  size_t write(uint8_t byte) override { return write(&byte, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  bool truncated() const { return truncated_; }

 private:
  String& target_;
  size_t limit_;
  bool truncated_ = false;
};

bool begin(HTTPClient& client, WiFiClientSecure& transport, const char* url) {
  transport.setInsecure();  // sem validação de certificado: dados públicos, somente leitura
  client.setTimeout(kTimeoutMs);
  client.setConnectTimeout(kTimeoutMs);
  client.setUserAgent(kUserAgent);
  client.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!client.begin(transport, url)) return false;

  const int status = client.GET();
  if (status != HTTP_CODE_OK) {
    log_w("HTTP %d em %s", status, url);
    client.end();
    return false;
  }
  return true;
}

}  // namespace

bool get(const char* url, String& body) {
  WiFiClientSecure transport;
  HTTPClient client;
  if (!begin(client, transport, url)) return false;
  body = "";
  const int size = client.getSize();
  if (size > 0) body.reserve(std::min(static_cast<size_t>(size), kMaxBodyBytes));
  CappedSink sink(body, kMaxBodyBytes);
  const bool ok = client.writeToStream(&sink) >= 0 || sink.truncated();
  client.end();
  return ok && body.length() > 0;
}

size_t download(const char* url, uint8_t* buffer, size_t capacity) {
  WiFiClientSecure transport;
  HTTPClient client;
  if (!begin(client, transport, url)) return 0;

  const int size = client.getSize();
  size_t received = 0;
  if (size > 0 && static_cast<size_t>(size) <= capacity) {
    transport.setTimeout(kTimeoutMs);
    received = transport.readBytes(buffer, size);
  }
  client.end();
  return received == static_cast<size_t>(size) ? received : 0;
}

}  // namespace http
