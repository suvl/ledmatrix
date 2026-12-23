// Host test for arduino/ledmatrix/lang.h (the language codes, the Accept-Language header, and which language the setup page speaks).
// Run from the repo root:
//   c++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -Iarduino/ledmatrix tools/test_lang.cpp -o <scratch>/test_lang && <scratch>/test_lang
#include <stdio.h>
#include <string>
#include <vector>

#include "lang.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("    FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define SECTION(name) printf("%s\n", name)

using lang::Id;

// The header's language as its code, "-" when it names none of ours. The bytes are copied to a buffer of exactly their size, so the
// address sanitizer sees any read past the end.
static std::string accept(const std::string &header) {
  std::vector<char> exact(header.begin(), header.end());
  Id id = Id::En;
  return lang::fromAcceptLanguage(exact.data(), exact.size(), id) ? lang::code(id) : "-";
}

int main() {
  SECTION("codes");
  for (int i = 0; i < lang::COUNT; i++) {
    Id id = lang::DEFAULT_ID;
    CHECK(lang::parse(lang::CODES[i], id) && (int)id == i);
    CHECK(std::string(lang::code((Id)i)) == lang::CODES[i]);
    CHECK(std::string(lang::tag((Id)i)).rfind(lang::CODES[i], 0) == 0);
    CHECK(lang::NAMES[i] && lang::NAMES[i][0]);
  }
  CHECK(std::string(lang::code((Id)200)) == "en");  // a damaged value never reads past the table
  CHECK(std::string(lang::tag((Id)200)) == "en");
  for (const char *bad : {"", "EN", "Pt", "pt-PT", "pt ", " pt", "de", "e", "eng", "<script>"}) {
    Id id = Id::Fr;
    CHECK(!lang::parse(bad, id));
    CHECK(id == Id::Fr);  // untouched
  }
  Id untouched = Id::Pt;
  CHECK(!lang::parse(nullptr, untouched) && untouched == Id::Pt);

  SECTION("Accept-Language: what phones send");
  CHECK(accept("pt-PT,pt;q=0.9,en;q=0.8") == "pt");
  CHECK(accept("pt-BR,pt;q=0.9,en-US;q=0.8,en;q=0.7") == "pt");
  CHECK(accept("fr-CA,fr;q=0.9") == "fr");
  CHECK(accept("en-GB,en;q=0.9,fr;q=0.8") == "en");
  CHECK(accept("fr") == "fr");
  CHECK(accept("PT-pt") == "pt");

  SECTION("Accept-Language: order and q");
  CHECK(accept("en;q=0.5,fr;q=0.9") == "fr");
  CHECK(accept("fr;q=0.8,pt;q=0.8") == "fr");           // a tie: the first one
  CHECK(accept("en;q=0.85,pt;q=0.851") == "pt");
  CHECK(accept("de-DE,de;q=0.9,fr;q=0.4,en;q=0.3") == "fr");  // the best of the ones we have
  CHECK(accept("pt;q=0,en;q=0.1") == "en");             // q=0 means "not this one"
  CHECK(accept("pt;q=0") == "-");
  CHECK(accept("pt;q=0.000") == "-");
  CHECK(accept(" fr ; q=0.7 ,\ten ; Q=0.6 ") == "fr");
  CHECK(accept("pt;level=1;q=0.2,fr;q=0.3") == "fr");
  CHECK(accept("pt;q=1.000,fr") == "pt");
  CHECK(accept("pt;q=0.1239999,fr;q=0.123") == "pt");   // digits after the third are ignored, so this is a tie

  SECTION("Accept-Language: nothing for us");
  for (const char *none : {"", "*", "de", "de-DE,es;q=0.5", "*;q=0.5", ",", ",,,", ";", ";q=1", "-", "-pt", "p", "ptx", "por", "english", "e n"}) CHECK(accept(none) == "-");
  Id id = Id::Fr;
  CHECK(!lang::fromAcceptLanguage(nullptr, 0, id) && id == Id::Fr);
  CHECK(!lang::fromAcceptLanguage(nullptr, 50, id) && id == Id::Fr);
  CHECK(!lang::fromAcceptLanguage("de", 2, id) && id == Id::Fr);

  SECTION("Accept-Language: hostile input");
  // An entry with a malformed q is skipped, the others still count.
  for (const char *q : {"", "abc", "2", "1.5", "1.001", "-1", "0,", ".9", "0x1", "0.9.9", "1e9", "99999999999999999999", "0.5 0.6"})
    CHECK(accept(std::string("pt;q=") + q + ",fr;q=0.1") == "fr");
  CHECK(accept("fr;q=0." + std::string(400, '9')) == "fr");
  CHECK(accept(std::string("pt\0,fr", 6)) == "fr");
  CHECK(accept("\xff\xfe\x80,\xc3\xa9;q=\xff,fr") == "fr");
  CHECK(accept(std::string(100000, ',')) == "-");
  CHECK(accept(std::string(100000, ';')) == "-");
  CHECK(accept(std::string(100000, 'p')) == "-");
  CHECK(accept("fr," + std::string(100000, 'x')) == "fr");
  // The limit: an entry that crosses it is dropped whole, never read as something shorter.
  {
    std::string pad(lang::MAX_ACCEPT - 3, 'x');
    CHECK(accept(pad + ",pt") == "pt");                  // ends exactly at the limit
    CHECK(accept(pad + ",pt,fr") == "pt");
    CHECK(accept(pad + ",ptx") == "-");                  // cut to "pt" it would match
    CHECK(accept("en;q=0.1," + std::string(lang::MAX_ACCEPT - 12, 'x') + ",pt;q=0.05") == "en");
  }
  // Every short string over the characters that matter: nothing may read outside the buffer (address sanitizer).
  {
    const std::string set = "pt,;q=0.1- ";
    size_t n = 0;
    for (size_t len = 0; len <= 5; len++) {
      std::vector<size_t> d(len, 0);
      for (;;) {
        std::string s;
        for (size_t k : d) s += set[k];
        std::string r = accept(s);
        if (r != "-" && r != "pt") fails++;
        n++;
        size_t i = 0;
        while (i < len && ++d[i] == set.size()) d[i++] = 0;
        if (i == len) break;
      }
    }
    CHECK(n > 100000);
  }

  SECTION("the setup page's language");
  {
    auto page = [](const char *query, bool chosen, Id saved, const std::string &header) {
      return std::string(lang::code(lang::pageLanguage(query, chosen, saved, header.data(), header.size())));
    };
    CHECK(page("fr", true, Id::Pt, "en") == "fr");       // the chooser wins
    CHECK(page("", true, Id::Pt, "fr") == "pt");         // then the saved choice
    CHECK(page("", true, Id::En, "fr") == "en");         // English that somebody chose is a choice
    CHECK(page("", false, Id::En, "fr-CA,en;q=0.5") == "fr");  // never chosen: the phone's
    CHECK(page("", false, Id::En, "de") == "en");
    CHECK(page("", false, Id::En, "") == "en");
    CHECK(page("xx", false, Id::En, "pt") == "pt");      // an invalid ?lang= is as good as none
    CHECK(page("<script>", true, Id::Fr, "pt") == "fr");
    CHECK(page(nullptr, false, Id::En, "pt") == "pt");
  }

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
