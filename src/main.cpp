#include <atomic>

#include <Arduino.h>
#include <WiFi.h>

#include "app_config.h"
#include "board_pins.h"
#include "data/data_parsers.h"
#include "data/data_services.h"
#include "display/board_display.h"
#include "net/ota_update.h"
#include "net/wifi_setup.h"
#include "power/battery_monitor.h"
#include "ui/ui_screens.h"
#include "ui/ui_widgets.h"

namespace {

constexpr time_t kValidEpoch = 1700000000;  // antes disso o relógio ainda não foi sincronizado
constexpr uint32_t kNetworkTaskStack = 16384;
constexpr uint32_t kDiagnosticsIntervalMs = 5 * config::kMinuteMs;
constexpr uint32_t kTouchDebounceMs = 250;
constexpr uint32_t kButtonMinPressMs = 50;  // descarta o ruído mecânico do botão
constexpr uint32_t kSetupHoldMs = 2000;     // BOOT pressionado por esse tempo abre a configuração do Wi-Fi

enum class ButtonEvent : uint8_t { None, Click, Hold };

BoardDisplay display;
LGFX_Sprite canvas(&display);

ui::DashboardState state;
SemaphoreHandle_t stateMutex;
volatile uint32_t stateRevision = 0;
std::atomic<bool> networkPaused{false};
std::atomic<bool> networkBusy{false};
TaskHandle_t networkTaskHandle = nullptr;

ui::Screen activeScreens[sizeof(config::kScreens) / sizeof(config::kScreens[0])];
uint8_t activeScreenCount = 0;
uint8_t currentScreen = 0;

struct StateLock {
  StateLock() { xSemaphoreTake(stateMutex, portMAX_DELAY); }
  ~StateLock() { xSemaphoreGive(stateMutex); }
};

// Busca os dados em uma cópia e só então publica no estado compartilhado
template <typename T>
bool refresh(T ui::DashboardState::*field, bool (*fetch)(T&)) {
  T data;
  {
    StateLock lock;
    data = state.*field;
  }
  if (!fetch(data)) return false;
  StateLock lock;
  state.*field = data;
  stateRevision = stateRevision + 1;
  return true;
}

struct Service {
  ui::Screen screen;
  uint32_t intervalMs;
  bool (*run)();
  uint32_t nextRunMs;
  bool enabled;
};

Service services[] = {
    {ui::Screen::Weather, config::kWeatherIntervalMs, [] { return refresh(&ui::DashboardState::weather, services::fetchWeather); }},
    {ui::Screen::Currency, config::kCurrencyIntervalMs, [] { return refresh(&ui::DashboardState::currency, services::fetchCurrency); }},
    {ui::Screen::Crypto, config::kCryptoIntervalMs, [] { return refresh(&ui::DashboardState::crypto, services::fetchCrypto); }},
    {ui::Screen::Stocks, config::kStocksIntervalMs, [] { return refresh(&ui::DashboardState::stocks, services::fetchStocks); }},
    {ui::Screen::Commodities, config::kCommodityIntervalMs, [] { return refresh(&ui::DashboardState::commodities, services::fetchCommodities); }},
    {ui::Screen::News, config::kNewsIntervalMs, [] { return refresh(&ui::DashboardState::news, services::fetchNews); }},
    {ui::Screen::Video, config::kVideoIntervalMs, [] { return refresh(&ui::DashboardState::video, services::fetchVideo); }},
};

bool isTimeSynced() { return time(nullptr) > kValidEpoch; }

void selectActiveScreens() {
  for (ui::Screen screen : config::kScreens) {
    if (screen == ui::Screen::Video && config::kYoutubeChannelId[0] == '\0') continue;
    activeScreens[activeScreenCount++] = screen;
    for (Service& service : services) service.enabled |= service.screen == screen;
  }
  if (activeScreenCount == 0) activeScreens[activeScreenCount++] = ui::Screen::Clock;  // nenhuma tela válida
}

// Detecta o local e o fuso horário pela rede e refaz a consulta do clima.
// Repetida periodicamente para acompanhar o horário de verão.
void updatePlace() {
  static uint32_t nextAttemptMs = 0;
  if (!config::kDetectLocation || static_cast<int32_t>(millis() - nextAttemptMs) < 0) return;

  Place place;
  const bool ok = services::detectPlace(place);
  nextAttemptMs = millis() + (ok ? config::kPlaceIntervalMs : config::kRetryIntervalMs);
  if (!ok) return;
  if (place.hasUtcOffset) {
    char timezone[24];
    parsers::formatTimezone(place.utcOffsetSeconds, timezone, sizeof(timezone));
    setenv("TZ", timezone, 1);
    tzset();
  }
  StateLock lock;  // a tela lê o nome da cidade
  services::setPlace(place);
  for (Service& service : services) {
    if (service.screen == ui::Screen::Weather) service.nextRunMs = millis();
  }
}

void networkTask(void*) {
  for (;;) {
    networkBusy = true;  // antes de checar a pausa: quem pausa espera este sinal cair
    if (!networkPaused && WiFi.status() == WL_CONNECTED && isTimeSynced()) {
      updatePlace();
      for (Service& service : services) {
        if (networkPaused) break;
        if (!service.enabled || static_cast<int32_t>(millis() - service.nextRunMs) < 0) continue;
        const bool ok = service.run();
        service.nextRunMs = millis() + (ok ? service.intervalMs : config::kRetryIntervalMs);
      }
    }
    networkBusy = false;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

uint32_t screenDurationSeconds(ui::Screen screen) {
  for (const config::ScreenDuration& custom : config::kScreenDurations) {
    if (custom.screen == screen) return custom.seconds;
  }
  return config::kScreenRotationSeconds;
}

void changeScreen(int step) {
  currentScreen = (currentScreen + activeScreenCount + step) % activeScreenCount;
}

// BOOT: clique curto (ao soltar) avança; segurado abre a configuração do Wi-Fi
ButtonEvent readBootButton() {
  static uint32_t pressedSinceMs = 0;
  static bool holdFired = false;
  if (digitalRead(pins::kBootButton) == LOW) {
    if (pressedSinceMs == 0) pressedSinceMs = millis();
    if (holdFired || millis() - pressedSinceMs < kSetupHoldMs) return ButtonEvent::None;
    holdFired = true;
    return ButtonEvent::Hold;
  }
  const bool click = pressedSinceMs != 0 && !holdFired && millis() - pressedSinceMs >= kButtonMinPressMs;
  pressedSinceMs = 0;
  holdFired = false;
  return click ? ButtonEvent::Click : ButtonEvent::None;
}

// Toque na faixa esquerda volta; no restante da tela (ou clique no BOOT) avança
bool handleInput(bool buttonClicked) {
  static uint32_t lastTouchMs = 0;
  static bool wasTouched = false;
  int32_t x = 0;
  int32_t y = 0;
  const bool touched = display.getTouch(&x, &y);
  const bool tapped = touched && !wasTouched && millis() - lastTouchMs > kTouchDebounceMs;
  wasTouched = touched;
  if (!tapped && !buttonClicked) return false;

  if (tapped) lastTouchMs = millis();
  changeScreen(tapped && x < display.width() / 3 ? -1 : 1);
  return true;
}

// Brilho reduzido à noite
void updateBrightness(int hour) {
  static uint8_t current = config::kBrightness;
  const bool wraps = config::kNightStartHour > config::kNightEndHour;  // ex.: 22h às 7h
  const bool night = wraps ? hour >= config::kNightStartHour || hour < config::kNightEndHour
                           : hour >= config::kNightStartHour && hour < config::kNightEndHour;
  const uint8_t target = night ? config::kNightBrightness : config::kBrightness;
  if (target == current) return;
  current = target;
  display.setBrightness(target);
}

void renderDashboard(time_t now) {
  {
    StateLock lock;
    localtime_r(&now, &state.now);
    state.nowEpoch = now;
    ui::drawScreen(canvas, activeScreens[currentScreen], state);
  }
  updateBrightness(state.now.tm_hour);
  ui::drawPageDots(canvas, currentScreen, activeScreenCount);
  canvas.pushSprite(0, 0);
}

void renderMessage(const char* title, const char* detail) {
  ui::drawMessage(canvas, title, detail);
  canvas.pushSprite(0, 0);
}

// Pausa a tarefa de rede e espera a requisição em andamento terminar
void pauseNetwork(const char* title) {
  networkPaused = true;
  renderMessage(title, "Aguarde");
  while (networkBusy) delay(50);
}

void runWifiSetup() {
  pauseNetwork("Configurar Wi-Fi");
  wifi_setup::run(display, canvas);
  networkPaused = false;
}

const ota::Hooks kOtaHooks = {
    [] { pauseNetwork("Atualizando"); },
    [](uint8_t percent) {
      static uint8_t shown = 255;
      if (percent == shown) return;
      shown = percent;
      char detail[24];
      snprintf(detail, sizeof(detail), "%u%% - não desligue", percent);
      renderMessage("Atualizando", detail);
    },
    [](bool ok) {
      renderMessage(ok ? "Atualizado" : "Falha na atualização", ok ? "Reiniciando" : "Tente de novo");
      if (!ok) networkPaused = false;
    },
};

// Memória e pilha no monitor serial, para acompanhar vazamentos e folga da tarefa de rede
void logDiagnostics() {
  static uint32_t nextLogMs = 0;
  if (static_cast<int32_t>(millis() - nextLogMs) < 0) return;
  nextLogMs = millis() + kDiagnosticsIntervalMs;
  Serial.printf("[memoria] heap livre %u (mínimo %u, maior bloco %u) | PSRAM livre %u | pilha livre da rede %u\n",
                ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap(), ESP.getFreePsram(),
                networkTaskHandle ? uxTaskGetStackHighWaterMark(networkTaskHandle) : 0);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(pins::kAudioAmpEnable, OUTPUT);
  digitalWrite(pins::kAudioAmpEnable, HIGH);  // amplificador desligado
  pinMode(pins::kBootButton, INPUT_PULLUP);

  battery::begin();

  display.init();
  display.setRotation(config::kDisplayRotation);
  display.setBrightness(config::kBrightness);
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  canvas.createSprite(display.width(), display.height());

  state.city = services::currentPlace().city;
  state.newsSource = config::kNewsSource;
  state.cities = config::kWorldCities;
  state.cityCount = sizeof(config::kWorldCities) / sizeof(config::kWorldCities[0]);
  selectActiveScreens();

  String ssid;
  String password;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (wifi_setup::loadCredentials(ssid, password)) {
    renderMessage("Conectando", "Segure BOOT para trocar a rede");
    WiFi.begin(ssid.c_str(), password.c_str());
  } else {
    wifi_setup::run(display, canvas);
  }
  configTzTime(config::kTimezone, config::kNtpServer, "pool.ntp.org");

  stateMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(networkTask, "network", kNetworkTaskStack, nullptr, 1, &networkTaskHandle, 0);
}

void loop() {
  static time_t lastRenderedSecond = 0;
  static uint32_t lastRevision = 0;
  static uint32_t lastScreenChangeMs = 0;
  static bool ready = false;

  delay(20);
  logDiagnostics();
  ota::handle(kOtaHooks);
  const ButtonEvent button = readBootButton();
  if (button == ButtonEvent::Hold) {
    runWifiSetup();
    ready = false;
  }
  if (!isTimeSynced()) {
    if (WiFi.status() == WL_CONNECTED) renderMessage("Sincronizando", "Ajustando data e hora");
    delay(500);
    return;
  }

  bool dirty = !ready;
  ready = true;
  if (handleInput(button == ButtonEvent::Click)) {
    lastScreenChangeMs = millis();
    dirty = true;
  } else if (config::kScreenRotationSeconds > 0 &&
             millis() - lastScreenChangeMs > screenDurationSeconds(activeScreens[currentScreen]) * 1000UL) {
    changeScreen(1);
    lastScreenChangeMs = millis();
    dirty = true;
  }

  const time_t now = time(nullptr);
  const bool isClock = activeScreens[currentScreen] == ui::Screen::Clock;
  dirty |= battery::update(state.battery) && activeScreens[currentScreen] == ui::Screen::Battery;
  dirty |= stateRevision != lastRevision;
  dirty |= isClock ? now != lastRenderedSecond : now / 60 != lastRenderedSecond / 60;
  if (!dirty) return;

  lastRevision = stateRevision;
  lastRenderedSecond = now;
  renderDashboard(now);
}
