#pragma once

#include <stdint.h>

#include "ui/ui_screens.h"

// Ajustes do painel. Credenciais de Wi-Fi ficam em secrets.h.
namespace config {

// Telas exibidas, na ordem de rotação (remova as que não quiser)
constexpr ui::Screen kScreens[] = {
    ui::Screen::Clock, ui::Screen::WorldClock, ui::Screen::Weather, ui::Screen::Currency,   ui::Screen::Crypto, ui::Screen::Stocks,
    ui::Screen::Commodities, ui::Screen::News,  ui::Screen::Battery};
constexpr uint32_t kScreenRotationSeconds = 30;  // padrão; 0 = troca apenas pelo toque

// Tempo de cada tela; as que não estiverem aqui usam o padrão acima
struct ScreenDuration {
  ui::Screen screen;
  uint32_t seconds;
};
constexpr ScreenDuration kScreenDurations[] = {
    {ui::Screen::Clock, 30},    {ui::Screen::WorldClock, 20}, {ui::Screen::Weather, 30},
    {ui::Screen::Currency, 30}, {ui::Screen::Crypto, 30},     {ui::Screen::Stocks, 40},
    {ui::Screen::Commodities, 45}, {ui::Screen::News, 30},    {ui::Screen::Battery, 20}};

// Tela
constexpr uint8_t kDisplayRotation = 1;  // paisagem: 1 ou 3 (invertida)
constexpr bool kDisplayInvertColors = true;  // painel IPS; troque se as cores saírem negativas
constexpr uint8_t kTouchRotationOffset = 2;  // 0 a 3: alinha o toque com a imagem (2 = 180 graus)
constexpr uint8_t kBrightness = 200;      // 0 a 255
constexpr uint8_t kNightBrightness = 30;  // entre as horas abaixo; igual a kBrightness desativa
constexpr uint8_t kNightStartHour = 22;
constexpr uint8_t kNightEndHour = 7;

// Atualização pelo Wi-Fi: endereço <nome>.local; a senha fica em secrets.h
constexpr char kOtaHostname[] = "painel-esp32";

// Fusos: até 3 cidades, com o deslocamento padrão em relação ao UTC (em minutos) e a regra de
// horário de verão (None, UnitedStates ou Europe). A primeira aparece em destaque.
constexpr CityZone kWorldCities[] = {{"Brasília", -3 * 60, DstRule::None},
                                     {"Nova York", -5 * 60, DstRule::UnitedStates},
                                     {"Lisboa", 0, DstRule::Europe}};

// Bateria: a tensão chega ao ADC por um divisor resistivo. Se a tensão exibida não bater com a de um
// multímetro, ajuste: novo valor = valor atual x (tensão real / tensão exibida)
constexpr float kBatteryDividerRatio = 2.0f;

// Data e hora
constexpr char kTimezone[] = "<-04>4";  // reserva, formato POSIX: Cuiabá "<-04>4", Brasília "<-03>3"
constexpr char kNtpServer[] = "a.st1.ntp.br";

// Local: usado pelo clima (Open-Meteo). Mantenha coerente com kTimezone.
// Com a detecção ligada, cidade, coordenadas e fuso horário vêm do endereço de rede (ipwho.is);
// os valores deste arquivo valem enquanto a detecção não responde ou se ela estiver desligada.
constexpr bool kDetectLocation = true;
constexpr char kCityName[] = "Cuiabá";
constexpr float kLatitude = -15.6014f;
constexpr float kLongitude = -56.0979f;

// Cripto (CoinGecko): a primeira moeda fica em destaque
struct Coin {
  const char* id;
  const char* symbol;
};
constexpr Coin kCoins[] = {{"bitcoin", "BTC"}, {"ethereum", "ETH"}, {"solana", "SOL"}, {"ripple", "XRP"}};
constexpr char kCryptoCurrency[] = "brl";
constexpr char kCryptoCurrencyLabel[] = "R$";

// Bolsa (Yahoo Finance): o primeiro ativo fica em destaque
struct Stock {
  const char* symbol;  // codificado para URL: ^ = %5E; ações da B3 terminam em .SA (ex.: PETR4.SA)
  const char* label;
  bool isIndex;
};
constexpr Stock kStocks[] = {{"%5EBVSP", "IBOVESPA", true}, {"%5EGSPC", "S&P 500", true}, {"%5EIXIC", "Nasdaq", true}};

// Agro (IMEA, Mato Grosso): cadeia e indicador do preço disponível de cada produto, como no site do IMEA
struct Commodity {
  const char* name;
  uint8_t chainId;
  const char* indicatorId;
};
constexpr Commodity kCommodities[] = {{"Soja", 4, "708192508838936580"},
                                      {"Milho", 3, "708192508838936581"},
                                      {"Algodão", 1, "708192508935405570"}};

// Notícias (RSS)
constexpr char kNewsFeedUrl[] = "https://g1.globo.com/rss/g1/";
constexpr char kNewsSource[] = "g1";

// Intervalos de atualização
constexpr uint32_t kMinuteMs = 60UL * 1000;
constexpr uint32_t kWeatherIntervalMs = 15 * kMinuteMs;
constexpr uint32_t kCurrencyIntervalMs = 10 * kMinuteMs;
constexpr uint32_t kCryptoIntervalMs = 5 * kMinuteMs;
constexpr uint32_t kStocksIntervalMs = 5 * kMinuteMs;
constexpr uint32_t kCommodityIntervalMs = 120 * kMinuteMs;  // o IMEA publica uma vez por dia útil; ~3 MB por consulta
constexpr uint32_t kNewsIntervalMs = 2 * kMinuteMs;   // avança uma manchete por ciclo
constexpr uint32_t kPlaceIntervalMs = 24 * 60 * kMinuteMs;  // refaz a detecção de local e fuso
constexpr uint32_t kRetryIntervalMs = 30UL * 1000;

}  // namespace config
