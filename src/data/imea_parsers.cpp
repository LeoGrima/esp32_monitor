#include <stdio.h>
#include <string.h>

#include <ArduinoJson.h>

#include "data_parsers.h"

namespace parsers {

void JsonObjectStream::feed(const char* data, size_t size) {
  for (size_t i = 0; i < size; ++i) {
    const char c = data[i];
    if (depth_ == 0) {
      if (c != '{') continue;  // colchetes, vírgulas e espaços entre os objetos
      length_ = 0;
      overflow_ = false;
    }
    if (length_ + 1 < kMaxObjectSize) buffer_[length_++] = c;
    else overflow_ = true;

    if (inString_) {
      if (escaped_) escaped_ = false;
      else if (c == '\\') escaped_ = true;
      else if (c == '"') inString_ = false;
    } else if (c == '"') {
      inString_ = true;
    } else if (c == '{') {
      ++depth_;
    } else if (c == '}' && --depth_ == 0 && !overflow_) {
      buffer_[length_] = '\0';
      handler_(buffer_);
    }
  }
}

bool addImeaQuote(const char* object, const char* indicatorId, CommodityQuote& quote) {
  if (strstr(object, indicatorId) == nullptr) return false;  // filtro rápido: quase todas as linhas são de outros indicadores

  JsonDocument doc;
  if (deserializeJson(doc, object)) return false;
  const char* id = doc["IndicadorFinalId"];
  const char* published = doc["DataPublicacao"];  // "AAAA-MM-DD HH:MM:SS"
  const char* type = doc["TipoLocalidadeId"];     // "1" = estado; demais = cidades
  if (id == nullptr || strcmp(id, indicatorId) != 0 || published == nullptr || strlen(published) < 10 ||
      type == nullptr || doc["Valor"].isNull()) {
    return false;
  }

  const int order = strncmp(published, quote.date, 10);
  if (order < 0) return true;  // publicação mais antiga que a já lida
  if (order > 0) {             // publicação mais recente: recomeça
    const char* name = quote.name;
    quote = CommodityQuote();
    quote.name = name;
    snprintf(quote.date, sizeof(quote.date), "%.10s", published);
  }

  const float value = doc["Valor"];
  snprintf(quote.unit, sizeof(quote.unit), "%s", doc["UnidadeSigla"] | "");
  if (strcmp(type, "1") == 0) {
    quote.price = value;
    quote.pctChange = doc["Variacao"] | 0.0f;
    quote.valid = true;
  } else {
    quote.minPrice = quote.minPrice == 0 ? value : (value < quote.minPrice ? value : quote.minPrice);
    quote.maxPrice = value > quote.maxPrice ? value : quote.maxPrice;
  }
  return true;
}

}  // namespace parsers
