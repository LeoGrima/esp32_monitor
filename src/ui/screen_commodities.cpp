#include <stdio.h>

#include "fonts/ui_fonts.h"
#include "ui_screens.h"
#include "ui_theme.h"
#include "ui_widgets.h"

namespace ui {
namespace {

constexpr int kRowGap = 6;
constexpr int kNameColumn = 100;
constexpr int kChangeWidth = 84;
constexpr uint32_t kAccents[kMaxCommodities] = {0x7BC67Eu, 0xF2C94Cu, 0xF1F5FBu};  // soja, milho, algodão

void drawRow(LovyanGFX& gfx, const Rect& row, const CommodityQuote& quote, uint32_t accent) {
  fillPanel(gfx, row, 12);
  gfx.fillSmoothRoundRect(row.x + 6, row.y + 10, 4, row.h - 20, 2, accent);

  const int left = row.x + 18;
  gfx.setTextDatum(lgfx::top_left);
  gfx.setFont(&fonts().medium);
  gfx.setTextColor(color::kText);
  gfx.drawString(quote.name, left, row.y + 9);
  gfx.setFont(&fonts().small);
  gfx.setTextColor(color::kTextMuted);
  gfx.drawString(quote.valid ? quote.unit : "", left, row.y + 32);

  const int priceX = row.x + kNameColumn;
  gfx.setFont(&fonts().title);
  gfx.setTextColor(color::kText);
  gfx.drawString(quote.valid ? formatDecimal(quote.price, 2) : "--", priceX, row.y + 6);
  if (!quote.valid) return;

  if (quote.minPrice > 0) {
    char low[16];
    char text[40];
    snprintf(low, sizeof(low), "%s", formatDecimal(quote.minPrice, 2));
    snprintf(text, sizeof(text), "cidades: %s a %s", low, formatDecimal(quote.maxPrice, 2));
    gfx.setFont(&fonts().small);
    gfx.setTextColor(color::kTextMuted);
    gfx.drawString(text, priceX, row.y + 34);
  }
  drawChange(gfx, row.x + row.w - kChangeWidth, row.y + 20, quote.pctChange, 2, nullptr);
}

// "AAAA-MM-DD" -> "IMEA DD/MM"
const char* sourceLabel(const CommodityData& commodities) {
  static char buffer[16];
  for (uint8_t i = 0; i < commodities.count; ++i) {
    const char* date = commodities.items[i].date;
    if (!commodities.items[i].valid || date[0] == '\0') continue;
    snprintf(buffer, sizeof(buffer), "IMEA %.2s/%.2s", date + 8, date + 5);
    return buffer;
  }
  return "IMEA";
}

}  // namespace

void drawCommoditiesScreen(LovyanGFX& gfx, const CommodityData& commodities) {
  fillBackground(gfx, 0x0A1F14u, 0x3B4A16u);
  drawHeader(gfx, "Agro MT", sourceLabel(commodities), color::kTextMuted);

  if (commodities.count == 0) {
    gfx.setFont(&fonts().medium);
    gfx.setTextDatum(lgfx::middle_center);
    gfx.setTextColor(color::kTextMuted);
    gfx.drawString("Aguardando IMEA", gfx.width() / 2, gfx.height() / 2);
    return;
  }

  const int top = kHeaderBottom + 2;
  const int rowHeight = (gfx.height() - kFooterBottomGap - top) / kMaxCommodities;
  for (uint8_t i = 0; i < commodities.count; ++i) {
    const Rect row = {kPanelInset, top + i * rowHeight, gfx.width() - 2 * kPanelInset, rowHeight - kRowGap};
    drawRow(gfx, row, commodities.items[i], kAccents[i % kMaxCommodities]);
  }
}

}  // namespace ui
