#pragma once

#include <Arduino.h>

#include <functional>

namespace http {

// Recebe cada pedaço da resposta; retornar false interrompe o download
using ChunkHandler = std::function<bool(const uint8_t* data, size_t size)>;

// Entrega a resposta em pedaços, sem guardá-la inteira
bool stream(const char* url, const ChunkHandler& onChunk);

// Lê no máximo os primeiros 96 KB da resposta
bool get(const char* url, String& body);
// Baixa um arquivo binário para um buffer já alocado; retorna o tamanho (0 em caso de falha)
size_t download(const char* url, uint8_t* buffer, size_t capacity);

}  // namespace http
