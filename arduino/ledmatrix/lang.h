// The languages the display speaks: the panel's screens, the setup page and the portal. Pure C++ with no Arduino includes, like
// devicename.h, so the laptop tests build it (tools/test_lang.cpp).
//
// The code ("en", "pt", "fr") is what the settings JSON, the flash store and the string files use. "pt" is European Portuguese and
// "fr" is the French of France. The words themselves are not here: the panel's are in shared/panel_strings.json, the portal's in
// portal/i18n/, the setup page's in setuppage.h.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace lang {

enum class Id : uint8_t { En = 0, Pt = 1, Fr = 2 };
constexpr int COUNT = 3;
constexpr Id DEFAULT_ID = Id::En;  // not DEFAULT: Arduino.h has a macro of that name

constexpr const char *CODES[COUNT] = {"en", "pt", "fr"};             // settings JSON, flash, string files
constexpr const char *TAGS[COUNT] = {"en", "pt-PT", "fr-FR"};        // HTML lang attribute, browser date formats
constexpr const char *NAMES[COUNT] = {"English", "Português", "Français"};  // each in its own language (UTF-8), for the choosers

inline const char *code(Id id) { return CODES[(int)id < COUNT ? (int)id : 0]; }
inline const char *tag(Id id) { return TAGS[(int)id < COUNT ? (int)id : 0]; }

// Exactly one of CODES; `out` is untouched when this returns false.
inline bool parse(const char *s, Id &out) {
  if (!s) return false;
  for (int i = 0; i < COUNT; i++)
    if (strcmp(s, CODES[i]) == 0) { out = (Id)i; return true; }
  return false;
}

// ---- which language the setup page speaks ----
// The best of our languages in an Accept-Language header such as "pt-BR,pt;q=0.9,en;q=0.8": the highest q wins, the first one on a tie,
// and only the part before the first "-" counts (pt-BR gets pt, fr-CA gets fr). Languages we do not have, "*", q=0 and malformed entries
// are skipped. The header comes from outside, so this only reads inside s[0..len), allocates nothing and looks at no more than
// MAX_ACCEPT bytes (an entry cut off by that limit is dropped). `out` is untouched when this returns false.
constexpr size_t MAX_ACCEPT = 512;

inline bool acceptSpace(char c) { return c == ' ' || c == '\t'; }

// "1", "0.85", "0." and so on as thousandths; -1 for anything else (also for more than 1). Digits after the third are ignored.
inline int acceptQ(const char *s, size_t len) {
  if (len < 1 || (s[0] != '0' && s[0] != '1')) return -1;
  int q = (s[0] - '0') * 1000, unit = 100;
  if (len > 1 && s[1] != '.') return -1;
  for (size_t i = 2; i < len; i++) {
    if (s[i] < '0' || s[i] > '9') return -1;
    q += (s[i] - '0') * unit;
    unit /= 10;
  }
  return q > 1000 ? -1 : q;
}

inline bool fromAcceptLanguage(const char *s, size_t len, Id &out) {
  if (!s) return false;
  if (len > MAX_ACCEPT) {
    len = MAX_ACCEPT;
    while (len > 0 && s[len] != ',') len--;
  }
  int best = 0;  // so q=0 ("not this one") never wins
  for (size_t at = 0; at < len;) {
    size_t end = at;
    while (end < len && s[end] != ',') end++;
    size_t tagEnd = at;
    while (tagEnd < end && s[tagEnd] != ';') tagEnd++;

    // the parameters: only q means anything here
    int q = 1000;
    for (size_t p = tagEnd; p < end;) {
      size_t a = p + 1, b = a;
      while (b < end && s[b] != ';') b++;
      p = b;
      while (a < b && acceptSpace(s[a])) a++;
      while (b > a && acceptSpace(s[b - 1])) b--;
      if (b - a >= 2 && (s[a] == 'q' || s[a] == 'Q') && s[a + 1] == '=') q = acceptQ(s + a + 2, b - a - 2);
    }

    size_t a = at, b = tagEnd;
    while (a < b && acceptSpace(s[a])) a++;
    while (b > a && acceptSpace(s[b - 1])) b--;
    size_t n = 0;
    while (a + n < b && s[a + n] != '-') n++;
    if (q > best)
      for (int i = 0; i < COUNT; i++) {
        size_t k = 0;
        while (k < n && CODES[i][k] && (s[a + k] | 0x20) == CODES[i][k]) k++;  // | 0x20: lower case, for letters
        if (k == n && !CODES[i][k]) { best = q; out = (Id)i; break; }
      }
    at = end + 1;
  }
  return best > 0;
}

// The setup page's language: ?lang= when it is one of ours, else the saved language when somebody chose one, else the phone's, else
// the default.
inline Id pageLanguage(const char *query, bool chosen, Id saved, const char *accept, size_t acceptLen) {
  Id id = DEFAULT_ID;
  if (parse(query, id)) return id;
  if (chosen) return saved;
  fromAcceptLanguage(accept, acceptLen, id);
  return id;
}

}  // namespace lang
