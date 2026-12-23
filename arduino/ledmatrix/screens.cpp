#include "screens.h"

#include <Arduino.h>
#include <Fonts/TomThumb.h>
#include <math.h>

#include "art.h"
#include "display.h"
#include "paneltext.h"
#include "sample_data.h"
#include "xmas.h"

namespace {

constexpr uint16_t c565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
constexpr uint16_t WHITE = c565(255, 255, 255);
constexpr uint16_t AMBER = c565(255, 176, 0);
constexpr uint16_t BLUE = c565(40, 110, 255);
constexpr uint16_t GREEN = c565(0, 220, 90);
constexpr uint16_t RED = c565(255, 40, 40);
constexpr uint16_t GREY = c565(130, 130, 140);
constexpr uint16_t CYAN = c565(0, 200, 230);
constexpr uint16_t DARKBLUE = c565(0, 40, 90);

const char DEG6 = (char)248;  // degree sign in the default 6x8 font (CP437 table)
// Tom Thumb's extended glyphs (with the degree sign) are switched off in the library header, so in
// 4x6 strings a '^' stands for a degree ring that tt() draws pixel by pixel.

// ---- text helpers: draw a string that must fit maxW pixels, cut it like the panel would, log once ------
String seen[8];
int seenCount = 0;
void warnCut(const String &full, const String &cut) {
  for (int i = 0; i < seenCount; i++)
    if (seen[i] == full) return;
  if (seenCount < 8) seen[seenCount++] = full;
  Serial.printf("TRUNC \"%s\" -> \"%s\"\n", full.c_str(), cut.c_str());
}

void useDefaultFont(int size = 1) {
  matrix.setFont(nullptr);
  matrix.setTextSize(size);
  matrix.setTextWrap(false);
}
void useTinyFont() {
  matrix.setFont(&TomThumb);
  matrix.setTextSize(1);
  matrix.setTextWrap(false);
}
int tinyWidth(const String &s) {
  useTinyFont();
  int16_t x1, y1;
  uint16_t w, h;
  matrix.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  return x1 + (int)w;
}
int centerX(int w) {
  int x = (PANEL_W - w) / 2;
  return x < 0 ? 0 : x;
}

// 6x8 font. y is the top of the glyphs. Returns the pixel width drawn.
int t6(int x, int y, const String &s, uint16_t color, int maxW, int size = 1) {
  String t = s;
  while (t.length() && (int)t.length() * 6 * size > maxW) t.remove(t.length() - 1);
  if (t != s) warnCut(s, t);
  useDefaultFont(size);
  matrix.setCursor(x, y);
  matrix.setTextColor(color);
  matrix.print(t);
  return (int)t.length() * 6 * size;
}
// Width of a 4x6 string where '^' is a 3 px degree ring followed by a 1 px gap.
int ttWidth(const String &s) {
  int i = s.indexOf('^');
  if (i < 0) return tinyWidth(s);
  String left = s.substring(0, i);
  return tinyWidth(left) + (left.length() ? 1 : 0) + 4 + ttWidth(s.substring(i + 1));
}
// 4x6 font. base is the baseline row (glyphs occupy rows base-5 .. base-1).
void tt(int x, int base, const String &s, uint16_t color, int maxW) {
  String t = s;
  while (t.length() && ttWidth(t) > maxW) t.remove(t.length() - 1);
  if (t != s) warnCut(s, t);
  int cx = x;
  String rest = t;
  for (;;) {
    int i = rest.indexOf('^');
    String part = i < 0 ? rest : rest.substring(0, i);
    useTinyFont();
    matrix.setCursor(cx, base);
    matrix.setTextColor(color);
    matrix.print(part);
    if (i < 0) break;
    cx += tinyWidth(part) + (part.length() ? 1 : 0);
    int y = base - 5;
    matrix.drawPixel(cx + 1, y, color);
    matrix.drawPixel(cx, y + 1, color);
    matrix.drawPixel(cx + 2, y + 1, color);
    matrix.drawPixel(cx + 1, y + 2, color);
    cx += 4;
    rest = rest.substring(i + 1);
  }
  useDefaultFont();
}

// ---- the panel's own words (panel_strings.h) ------------------------------------------------------------------------------
// UTF-8 with accents, so they have their own two drawing functions; t6() and tt() above are for data, whose bytes are drawn as they are.
// Everything around a word that is written with it (numbers, dots) is plain ASCII, which is the same in both.
using panelstr::Key;
lang::Id curLang = lang::DEFAULT_ID;  // the language of the frame being drawn (drawScreen sets it; only the render task draws)
String say(Key k) { return String(panelstr::get(curLang, k)); }

paneltext::Metrics tinyMetrics(char c) {
  if (c < TomThumb.first || c > TomThumb.last) return paneltext::NO_GLYPH;
  const GFXglyph &g = TomThumb.glyph[c - TomThumb.first];
  return {g.xOffset + g.width, g.xAdvance};
}
int wordWidth(const String &s) { return paneltext::tinyWidth(s.c_str(), 1, tinyMetrics); }  // in the 4x6 font
int letters(const String &s) { return paneltext::length(s.c_str()); }
// The text without its last character (which may be two bytes).
String dropLast(const String &s) {
  int n = (int)s.length() - 1;
  while (n > 0 && ((uint8_t)s.c_str()[n] & 0xC0) == 0x80) n--;
  return n > 0 ? s.substring(0, n) : String("");
}
// Draws without cutting; returns the x after the text.
int drawWord(int x, int y, const String &s, uint16_t color, bool small, int size = 1) {
  if (small) useTinyFont();
  else useDefaultFont(size);
  matrix.setTextColor(color);
  int end = paneltext::draw(
      s.c_str(), x, y, small, size,
      [&](char c, int cx) {
        matrix.setCursor(cx, y);
        matrix.print(c);
        return small ? tinyMetrics(c).advance : 6 * size;
      },
      [&](int px, int py) { matrix.fillRect(px, py, size, size, color); });
  useDefaultFont();
  return end;
}
// 6x8 font, y is the top of the letters, like t6().
void t6Word(int x, int y, const String &s, uint16_t color, int maxW) {
  String t = s;
  while (t.length() && letters(t) * 6 > maxW) t = dropLast(t);
  if (t != s) warnCut(s, t);
  drawWord(x, y, t, color, false);
}
// 4x6 font, base is the baseline, like tt(). Returns the x after the text.
int ttWord(int x, int base, const String &s, uint16_t color, int maxW) {
  String t = s;
  while (t.length() && wordWidth(t) > maxW) t = dropLast(t);
  if (t != s) warnCut(s, t);
  return drawWord(x, base, t, color, true);
}

// A real logo, or (demo data only) the placeholder art, or nothing: a plane with no logo gets the whole width for text.
static bool flightHasLogo(const SampleFlight &f) { return f.logoPx || !f.code; }
static void drawFlightLogo(const SampleFlight &f) {
  if (f.logoPx) drawLogoPixels(1, 0, f.logoPx);
  else if (!f.code) drawLogo(1, 0, f.logo);
}

// ---- flight card ------------------------------------------------------------------------------------------
// Pixel drift shifts the finished picture one pixel right and down, so column 63 and row 31 must stay black. Text that
// starts at column tx gets 63 - tx pixels (it ends at column 62 at the latest). In the 4x6 font the descenders g j p q y
// reach the baseline row itself, so a line that can hold them has its baseline at row 30 at most.
void flightA(const SampleFlight &f) {
  drawFlightLogo(f);
  int x = flightHasLogo(f) ? 19 : 2, w = flightHasLogo(f) ? 44 : 60, tx = flightHasLogo(f) ? 1 : 2;
  t6(x, 1, f.airline, WHITE, w);
  t6(x, 9, f.route, CYAN, w);
  t6(tx, 17, f.type, AMBER, 62);
  tt(tx, 30, String(f.alt) + " " + f.spdVal + f.spdUnit, GREY, 63 - tx);
}
void flightB(const SampleFlight &f) {
  drawFlightLogo(f);
  int x = flightHasLogo(f) ? 19 : 2, w = flightHasLogo(f) ? 44 : 60, tx = flightHasLogo(f) ? 1 : 2;
  t6(x, 1, f.airline, WHITE, w);
  t6(x, 9, f.route, CYAN, w);
  tt(tx, 23, f.type, AMBER, 63 - tx);
  // "to" is our word, the place is the service's: drawn one after the other
  String prefix = say(Key::FlightTo) + " ";
  // The Portuguese and French words are longer than "to": when the line does not fit with the word, the place gets all of it.
  // (wordWidth leaves out the empty column after the last letter, hence the + 1.) English always keeps its "to".
  const bool keep = curLang == lang::Id::En || wordWidth(prefix) + 1 + ttWidth(f.destName) <= 63 - tx;
  int px = keep ? ttWord(tx, 30, prefix, GREY, 63 - tx) : tx;
  tt(px, 30, f.destName, GREY, 63 - px);
}
void flightC(const SampleFlight &f) {
  t6(2, 0, f.airline, WHITE, 60);
  t6(2, 8, f.route, CYAN, 60);
  tt(2, 20, f.type, AMBER, 60);
  tt(2, 26, String(f.alt) + " " + f.spdVal + f.spdUnit, GREY, 60);
  tt(2, 31, String(f.trackDeg) + '^' + " " + f.vr, GREY, 60);  // digits and f, t, s, /: nothing descends below baseline 31
}

// ---- weather ------------------------------------------------------------------------------------------------
WxKind iconKind(const char *icon) {
  if (strcmp(icon, "sun") == 0) return WxKind::Sun;
  if (strcmp(icon, "part") == 0) return WxKind::PartCloud;
  if (strcmp(icon, "rain") == 0) return WxKind::Rain;
  return WxKind::Cloud;
}
String iconText(const char *icon) {
  if (strcmp(icon, "sun") == 0) return say(Key::WxSun);
  if (strcmp(icon, "part") == 0) return say(Key::WxPart);
  if (strcmp(icon, "rain") == 0) return say(Key::WxRain);
  return say(Key::WxCloud);
}
// The example values the screens show when no service is configured. The example place is a word of ours, see weatherB.
LiveWeather demoWeather() {
  LiveWeather w;
  w.valid = true;
  w.hasT = w.hasHi = w.hasLo = w.hasPop = w.hasH3 = w.hasH6 = true;
  w.t = 18; w.hi = 21; w.lo = 12; w.pop = 10; w.h3t = 21; w.h6t = 15;
  strlcpy(w.icon, "part", sizeof(w.icon));
  strlcpy(w.h3i, "sun", sizeof(w.h3i));
  strlcpy(w.h6i, "rain", sizeof(w.h6i));
  return w;
}
String tempText(bool has, int v) { return has ? String(v) : String("--"); }

void weatherA(const LiveWeather &w) {
  drawWxIcon(1, 2, iconKind(w.icon), 16);
  String t = tempText(w.hasT, w.t);
  // -10 and colder: three characters of 12 px do not fit beside the icon, so the minus is a short bar and the rest moves 3 px right.
  int shift = 0;
  if (t.length() == 3 && t.c_str()[0] == '-') {
    matrix.fillRect(18, 9, 4, 2, WHITE);
    t = t.substring(1);
    shift = 3;
  }
  int x = t.length() == 1 ? 27 : 21;
  t6(x + shift, 3, t, WHITE, 26, 2);
  t6(45 + shift, 3, String(DEG6), WHITE, 6);
  t6(51 + shift, 3, "C", WHITE, 6);
  ttWord(2, 25, iconText(w.icon), AMBER, 60);
  String hi = w.hasHi ? String(w.hi) : String("-"), lo = w.hasLo ? String(w.lo) : String("-"), pop = "";
  if (w.hasPop) pop = String(" ") + String(w.pop) + "%";
  String line = say(Key::WxHigh) + hi + " " + say(Key::WxLow) + lo + pop;
  if (wordWidth(line) > 60) line = hi + "/" + lo + pop;  // the labels do not fit next to very cold values and 100 %: plain "high/low"
  ttWord(2, 31, line, GREY, 60);
}
void weatherB(const LiveWeather &w, bool example) {
  if (example || !w.loc[0]) {
    ttWord(2, 7, say(example ? Key::WxHome : Key::WxWeather), AMBER, 60);
  } else {
    String loc = w.loc;
    loc.toUpperCase();
    tt(2, 7, loc, AMBER, 60);
  }
  String t = tempText(w.hasT, w.t);
  t += DEG6;
  t += 'C';
  String c = iconText(w.icon);
  int y = paneltext::accented(c.c_str()) ? 9 : 10;  // an accent below would touch the big digits: they move up a row
  t6(centerX((int)t.length() * 12), y, t, WHITE, 62, 2);
  ttWord(centerX(wordWidth(c)), 30, c, GREY, 62);  // baseline 30: the y of "Cloudy" descends to the baseline row, row 31 stays black
}
// The three columns are labelled with the clock hour (24 h, board local time) each one refers to: now, +3 h, +6 h.
// Capital N, M and W cannot be told apart in the 3 px font, digits and "h" can. No clock yet: "--h".
void weatherC(const LiveWeather &w, const struct tm *clock) {
  struct Slot {
    const char *icon;
    bool has;
    int temp;
  };
  Slot slots[3] = {{w.icon, w.hasT, w.t}, {w.h3i, w.hasH3, w.h3t}, {w.h6i, w.hasH6, w.h6t}};
  for (int i = 0; i < 3; i++) {
    int x0 = 2 + i * 21;
    char label[4] = "--h";
    if (clock) snprintf(label, sizeof(label), "%02dh", (clock->tm_hour + 3 * i) % 24);
    tt(x0 + (19 - ttWidth(label)) / 2, 7, label, AMBER, 19);  // columns are 19 px wide: the last one ends at column 62
    drawWxIcon(x0 + 3, 10, iconKind(slots[i].icon), 12);
    String t = (slots[i].has ? String(slots[i].temp) : String("--")) + '^';
    tt(x0 + (19 - ttWidth(t)) / 2, 29, t, WHITE, 19);
  }
}

// ---- headlines ----------------------------------------------------------------------------------------------
// `count` says how many characters a text has: bytes for a live headline, letters() for our own examples.
int byteCount(const String &s) { return (int)s.length(); }
int wrapLines(const String &text, int maxChars, int (*count)(const String &), String out[], int maxLines) {
  int n = 0, start = 0;
  String cur = "";
  while (start <= (int)text.length()) {
    int sp = text.indexOf(' ', start);
    String w = sp < 0 ? text.substring(start) : text.substring(start, sp);
    String cand = cur.length() ? cur + " " + w : w;
    if (count(cand) > maxChars && cur.length()) {
      if (n < maxLines) out[n++] = cur;
      cur = w;
    } else {
      cur = cand;
    }
    if (sp < 0) break;
    start = sp + 1;
  }
  if (cur.length() && n < maxLines) out[n++] = cur;
  return n;
}
void newsLabel(const UiState &ui, uint16_t color) {
  if (ui.headlineSource && ui.headlineSource[0]) tt(2, 6, ui.headlineSource, color, 60);
  else ttWord(2, 6, say(Key::News), color, 60);
}
void newsA(float t, const UiState &ui) {
  String h = ui.headline ? String(ui.headline) : say(SAMPLE_HEADLINES[(int)(t / 14) % SAMPLE_HEADLINE_COUNT]);
  matrix.fillRect(0, 0, PANEL_W, 8, DARKBLUE);
  newsLabel(ui, WHITE);
  float wpx = (float)letters(h) * 6;  // only used for the example headlines
  int x = ui.headline ? (int)(PANEL_W - (ui.headlineAgeMs / 1000.0f) * 24.0f)  // live: starts at the right edge, 24 px per second
                      : (int)(PANEL_W - (fmodf(t, 14.0f) / 14.0f) * (PANEL_W + wpx));
  if (!ui.headline) {
    drawWord(x, 16, h, AMBER, false);
    return;
  }
  useDefaultFont();
  matrix.setCursor(x, 16);
  matrix.setTextColor(AMBER);
  matrix.print(h);
}
void newsB(float t, const UiState &ui) {
  String h = ui.headline ? String(ui.headline) : say(SAMPLE_HEADLINES[(int)(t / 4) % SAMPLE_HEADLINE_COUNT]);
  newsLabel(ui, BLUE);
  String lines[12];
  int n = wrapLines(h, 15, ui.headline ? byteCount : letters, lines, 12);
  int pages = (n + 3) / 4;
  int page = pages > 0 ? (int)(((ui.headline ? ui.headlineAgeMs / 1000.0f : t) / 4)) % pages : 0;
  for (int i = 0; i < 4 && page * 4 + i < n; i++) {
    if (ui.headline) tt(2, 13 + i * 6, lines[page * 4 + i], WHITE, 62);
    else ttWord(2, 13 + i * 6, lines[page * 4 + i], WHITE, 62);
  }
}

// ---- idle ---------------------------------------------------------------------------------------------------
// "SAT 21 NOV". Not strftime(), which only knows English names here. Portuguese and French write a day below 10 without the zero.
String dateText(int weekday, int day, int month) {
  auto nth = [](Key first, int i, int count) { return say((Key)((int)first + ((i % count) + count) % count)); };  // the keys follow each other
  char num[8];
  snprintf(num, sizeof(num), curLang == lang::Id::En ? " %02d " : " %d ", day);
  return nth(Key::Day_0, weekday, 7) + num + nth(Key::Month_0, month, 12);
}
void idleClock(float t, uint32_t ms, bool h24, const struct tm *tmv) {
  unsigned hour, minute;
  String date;
  if (tmv) {
    hour = tmv->tm_hour;
    minute = tmv->tm_min;
    date = dateText(tmv->tm_wday, tmv->tm_mday, tmv->tm_mon);
  } else {
    // Demo clock: starts at 21:47 and advances with uptime.
    uint32_t minutes = 21 * 60 + 47 + ms / 60000;
    hour = (minutes / 60) % 24;
    minute = minutes % 60;
    date = dateText(6, 21, 10);  // Saturday 21 November
  }
  bool pm = hour >= 12;
  if (!h24) hour = hour % 12 == 0 ? 12 : hour % 12;
  char buf[8];
  snprintf(buf, sizeof(buf), "%02u%c%02u", hour, ((int)(t * 2) % 2 == 0) ? ':' : ' ', minute);
  t6(2, 4, buf, WHITE, 64, 2);
  if (!h24) date += pm ? " PM" : " AM";
  ttWord(centerX(wordWidth(date)), 29, date, GREY, 62);
}

// The address the portal answers at: "<display name>.local". A name that is long for the 64 px (the 4x6 font takes 4 px a character, so a
// name of 10 characters plus ".local" is about the most that fits) is cut by tt() like any other text; the IP address on the Connected
// screen is then the way to reach the display.
String portalHost(const UiState &ui) { return String(ui.deviceName && ui.deviceName[0] ? ui.deviceName : "ledmatrix") + ".local"; }

// ---- setup mode, layout B -------------------------------------------------------------------------------------
// Static on purpose: the owner has to read the password and type it on a phone, so nothing cycles.
// The network name is the display name. Up to 10 characters it is drawn big, as ever. A longer one is drawn in the 4x6 font on
// up to two lines of 15 characters (the longest name is 24), so the whole name can be read, and the rest moves down a little.
void setupScreen(const UiState &ui) {
  String ssid = ui.apSsid;
  if (ssid.length() <= 10) {
    t6(2, 0, ssid, AMBER, 62);
    ttWord(2, 14, say(Key::SetupPassword), GREY, 62);
    t6(2, 16, ui.apPass, WHITE, 62);
    tt(2, 30, ui.apIp, CYAN, 62);
  } else {
    tt(2, 5, ssid.substring(0, 15), AMBER, 62);
    if (ssid.length() > 15) tt(2, 11, ssid.substring(15, 30), AMBER, 62);
    ttWord(2, 18, say(Key::SetupPassword), GREY, 62);
    t6(2, 19, ui.apPass, WHITE, 62);
    tt(2, 31, ui.apIp, CYAN, 62);
  }
}

// ---- status screens ---------------------------------------------------------------------------------------------
void bootScreen(float t) {
  String name = "ledmatrix";
  t6(centerX((int)name.length() * 6), 7, name, WHITE, 62);
  String text = say(Key::Connecting);
  int x = centerX(wordWidth(text)) + 1;  // the word stands still in the middle while the dots after it come and go
  ttWord(x, 24, text + String("...").substring(0, 1 + (int)(t * 2) % 3), GREY, 50);
}
void connectedScreen(const UiState &ui) {
  ttWord(2, 8, say(Key::WifiOk), GREEN, 60);
  tt(2, 16, ui.staIp, WHITE, 62);
  tt(2, 24, portalHost(ui), CYAN, 62);
}
void noWifiScreen() {
  for (int i = 0; i < 12; i++) {
    matrix.drawPixel(3 + i, 9 + i, RED);
    matrix.drawPixel(14 - i, 9 + i, RED);
    matrix.drawPixel(4 + i, 9 + i, RED);
    matrix.drawPixel(13 - i, 9 + i, RED);
  }
  ttWord(20, 10, say(Key::Nowifi_1), RED, 44);
  ttWord(20, 17, say(Key::Nowifi_2), WHITE, 44);
  ttWord(20, 24, say(Key::Nowifi_3), GREY, 44);
}

// The message that points the owner to the portal, after something has failed for an hour (ticket 23). Drawn instead of
// weather or the clock for 5 s once a minute, so like them it must keep column 63 and row 31 black for the pixel drift.
void problemScreen(const UiState &ui) {
  t6Word(2, 1, say(Key::Problem_1), AMBER, 62);
  ttWord(2, 15, say(Key::Problem_2), WHITE, 60);
  ttWord(2, 22, say(Key::Problem_3), GREY, 60);
  tt(2, 29, portalHost(ui), CYAN, 60);
}

// ---- firmware update screens (ticket 33, shared/firmware-update.md) ---------------------------------------------------
// Drawn instead of the normal screens, never dimmed and never drifting, so these two may light column 63 and row 31
// (the countdown bar below does use row 31). They are static apart from the data in UpdateView.
constexpr int UPDATE_CODE_SECONDS = 180;  // how long a code is valid (the contract: 3 minutes); the countdown bar's full length
constexpr uint16_t TRACK = c565(40, 40, 50);

int clampInt(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// Ink width of a string in the 4x6 font at an integer scale (the library scales every pixel).
int ttWidthN(const String &s, int size) {
  useTinyFont();
  matrix.setTextSize(size);
  int16_t x1, y1;
  uint16_t w, h;
  matrix.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  useDefaultFont();
  return x1 + (int)w;
}
// The 4x6 font at an integer scale; base is the baseline row (the glyphs reach up to base - 5 * size).
void ttBig(int x, int base, const String &s, uint16_t color, int size) {
  useTinyFont();
  matrix.setTextSize(size);
  matrix.setCursor(x, base);
  matrix.setTextColor(color);
  matrix.print(s);
  useDefaultFont();
}

// The title of both screens: in the 6x8 font when it has at most 6 letters, else in the 4x6 font. Returns whether it is small.
bool updateTitle() {
  String s = say(Key::UpdTitle);
  bool small = letters(s) > 6;
  if (small) ttWord(2, 6, s, AMBER, 44);
  else t6Word(2, 0, s, AMBER, 36);
  return small;
}

// The authorisation code. Six digits do not fit the 6x8 font doubled (72 px), so they are the 4x6 font doubled: 6x10 px
// each, in two groups of three. The code is only ever drawn here, never logged.
void updateCodeScreen(const UpdateView &u) {
  updateTitle();
  int left = clampInt(u.secondsLeft, 0, 5999);
  char clockText[8];
  snprintf(clockText, sizeof(clockText), "%d:%02d", left / 60, left % 60);
  tt(62 - ttWidth(clockText), 6, clockText, left <= 30 ? RED : GREY, 30);  // m:ss, its last pixel in column 61

  String code = u.code;
  String a = code.substring(0, 3), b = code.length() > 3 ? code.substring(3) : String("");
  const int gap = b.length() ? 6 : 0;  // blank columns between the two groups
  int wa = ttWidthN(a, 2), wb = b.length() ? ttWidthN(b, 2) : 0;
  int x0 = centerX(wa + gap + wb);
  ttBig(x0, 19, a, WHITE, 2);
  if (b.length()) ttBig(x0 + wa + gap, 19, b, WHITE, 2);

  String hint = say(Key::UpdType);
  ttWord(centerX(wordWidth(hint)), 27, hint, GREY, 62);

  // Countdown bar on the last row: one pixel per three seconds, red for the last half minute.
  matrix.fillRect(2, PANEL_H - 1, 60, 1, TRACK);
  int fill = clampInt(left, 0, UPDATE_CODE_SECONDS) * 60 / UPDATE_CODE_SECONDS;
  if (fill > 0) matrix.fillRect(2, PANEL_H - 1, fill, 1, left <= 30 ? RED : AMBER);
}

// Download or install progress. With a version: its number in the 6x8 font, the bar, the status word. Without one (an uploaded
// file of unknown version) the status word takes the place of the number.
void updateProgressScreen(const UpdateView &u) {
  int pct = clampInt(u.percent, 0, 100);
  String p = String(pct) + "%";
  if (updateTitle()) tt(62 - ttWidth(p), 6, p, WHITE, 16);  // next to a long, small title. Right-aligned: its last pixel in column 61
  else t6(63 - (int)p.length() * 6, 0, p, WHITE, 26);

  bool hasVersion = u.version[0] != 0;
  String line = say(u.line);
  int barY;
  if (hasVersion) {
    t6(2, 9, String("v") + u.version, WHITE, 60);
    ttWord(2, paneltext::accented(line.c_str()) ? 31 : 30, line, CYAN, 60);  // an accent would touch the bar: one row lower
    barY = 18;
  } else {
    if (letters(line) <= 10) t6Word(2, 10, line, WHITE, 60);
    else ttWord(2, 16, line, WHITE, 60);  // a long word: the small font
    barY = 20;
  }

  matrix.drawRect(2, barY, 60, 6, GREY);
  int fill = pct * 58 / 100;
  if (fill > 0) matrix.fillRect(3, barY + 1, fill, 4, GREEN);
}

}  // namespace

void drawScreen(Screen s, uint8_t layout, uint32_t ms, int flightIdx, const UiState &ui) {
  curLang = ui.language;
  float t = ms / 1000.0f;
  const SampleFlight &sample = SAMPLE_FLIGHTS[((flightIdx % SAMPLE_FLIGHT_COUNT) + SAMPLE_FLIGHT_COUNT) % SAMPLE_FLIGHT_COUNT];
  const SampleFlight &f = ui.flight ? *ui.flight : sample;
  LiveWeather demo = demoWeather();
  const LiveWeather &w = ui.wx ? *ui.wx : demo;
  // Demo weather shows the same example hours as the preview (21h, 00h, 03h, like the 21:47 demo clock); live weather uses the board clock.
  struct tm demoClock = {};
  demoClock.tm_hour = 21;
  const struct tm *wxClock = ui.wx ? ui.clock : &demoClock;
  switch (s) {
    case Screen::Flight:
      if (layout == 0) flightA(f);
      else if (layout == 1) flightB(f);
      else flightC(f);
      break;
    case Screen::Weather:
      if (layout == 0) weatherA(w);
      else if (layout == 1) weatherB(w, !ui.wx);
      else weatherC(w, wxClock);
      break;
    case Screen::News:
      if (layout == 0) newsA(t, ui);
      else newsB(t, ui);
      break;
    case Screen::Idle:
      if (layout == 0) idleClock(t, ms, ui.clock24h, ui.clock);  // layout 1 is the clean black screen: draw nothing
      break;
    case Screen::Setup: setupScreen(ui); break;
    case Screen::Boot: bootScreen(t); break;
    case Screen::Connected: connectedScreen(ui); break;
    case Screen::NoWifi: noWifiScreen(); break;
    case Screen::Problem: problemScreen(ui); break;
    case Screen::UpdateCode: if (ui.update) updateCodeScreen(*ui.update); break;
    case Screen::Xmas: xmas::draw(layout, ms, ui.language, ui.clock, ui.wx); break;
    case Screen::UpdateProgress: if (ui.update) updateProgressScreen(*ui.update); break;
  }
}
