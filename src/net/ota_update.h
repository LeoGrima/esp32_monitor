#pragma once

#include <stdint.h>

// Atualização do firmware pelo Wi-Fi (ArduinoOTA). Desativada sem senha em secrets.h.
namespace ota {

struct Hooks {
  void (*onStart)();
  void (*onProgress)(uint8_t percent);
  void (*onFinish)(bool ok);  // com sucesso a placa reinicia logo depois
};

// Chamar no laço principal: inicia na primeira conexão e atende os pedidos de atualização
void handle(const Hooks& hooks);

}  // namespace ota
