#pragma once

// Opcional: copie para secrets.h (fora do Git) e preencha só o que usar. Valores vazios são ignorados.
namespace secrets {

// Rede padrão para placas sem toque; usada enquanto nenhuma outra for gravada pela tela
constexpr char kWifiSsid[] = "";
constexpr char kWifiPassword[] = "";

// Senha da atualização pelo Wi-Fi (OTA); vazia desativa
constexpr char kOtaPassword[] = "";

}  // namespace secrets
