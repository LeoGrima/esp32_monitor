#pragma once

#include <time.h>

#include <LovyanGFX.hpp>

#include "../model/dashboard_data.h"

namespace ui {

enum class Screen : uint8_t {
  Clock, WorldClock, Weather, Currency, Crypto, Stocks, Commodities, News, Video, Battery
};

struct DashboardState {
  WeatherData weather;
  CurrencyData currency;
  CryptoData crypto;
  StocksData stocks;
  CommodityData commodities;
  NewsData news;
  BatteryData battery;
  VideoData video;
  tm now = {};
  long long nowEpoch = 0;
  const CityZone* cities = nullptr;  // tela de fusos
  uint8_t cityCount = 0;
  const char* city = "";
  const char* newsSource = "";
};

void drawScreen(LovyanGFX& gfx, Screen screen, const DashboardState& state);
void drawMessage(LovyanGFX& gfx, const char* title, const char* detail);

void drawWeatherScreen(LovyanGFX& gfx, const WeatherData& weather, const char* city);
void drawCurrencyScreen(LovyanGFX& gfx, const CurrencyData& currency);
void drawCryptoScreen(LovyanGFX& gfx, const CryptoData& crypto);
void drawStocksScreen(LovyanGFX& gfx, const StocksData& stocks);
void drawCommoditiesScreen(LovyanGFX& gfx, const CommodityData& commodities);
void drawNewsScreen(LovyanGFX& gfx, const NewsData& news, const char* source);
void drawBatteryScreen(LovyanGFX& gfx, const BatteryData& battery);
void drawVideoScreen(LovyanGFX& gfx, const VideoData& video, long long nowEpoch);
void drawClockScreen(LovyanGFX& gfx, const tm& now);
void drawWorldClockScreen(LovyanGFX& gfx, const DashboardState& state);

}  // namespace ui
