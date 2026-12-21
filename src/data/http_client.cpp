#include "http_client.h"

#include <algorithm>

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

namespace http {
namespace {

constexpr uint32_t kTimeoutMs = 10000;
constexpr size_t kMaxBodyBytes = 96 * 1024;  // feeds grandes (g1 ~460 KB) são lidos só no começo
constexpr char kUserAgent[] = "Mozilla/5.0 (ESP32-S3) desk-dashboard";

// Destino da resposta que repassa cada pedaço; quando o leitor recusa, o HTTPClient para de ler
class ChunkSink : public Stream {
 public:
  explicit ChunkSink(const ChunkHandler& handler) : handler_(handler) {}

  size_t write(const uint8_t* data, size_t size) override {
    if (stopped_ || !handler_(data, size)) {
      stopped_ = true;
      return 0;
    }
    return size;
  }
  size_t write(uint8_t byte) override { return write(&byte, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  bool stopped() const { return stopped_; }

 private:
  const ChunkHandler& handler_;
  bool stopped_ = false;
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

bool stream(const char* url, const ChunkHandler& onChunk) {
  WiFiClientSecure transport;
  HTTPClient client;
  if (!begin(client, transport, url)) return false;
  ChunkSink sink(onChunk);
  const bool ok = client.writeToStream(&sink) >= 0 || sink.stopped();
  client.end();
  return ok;
}

bool get(const char* url, String& body) {
  body = "";
  const bool ok = stream(url, [&body](const uint8_t* data, size_t size) {
    const size_t accepted = std::min(size, kMaxBodyBytes - body.length());
    body.concat(reinterpret_cast<const char*>(data), accepted);
    return accepted == size;  // passou do limite: para de ler e fica com o começo
  });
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
