// Host test for arduino/ledmatrix/setuppage.h (the setup page, "Saved" and "Forgotten" in every language, and which network name a
// submitted form means).
// Run from the repo root:
//   c++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -Iarduino/ledmatrix tools/test_setuppage.cpp -o <scratch>/test_setuppage && <scratch>/test_setuppage
// Network names and passwords in here are made up.
#include <stdio.h>
#include <string>
#include <vector>

#include "setuppage.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("    FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define SECTION(name) printf("%s\n", name)

static size_t count(const std::string &h, const std::string &needle) {
  size_t n = 0, at = 0;
  while ((at = h.find(needle, at)) != std::string::npos) { n++; at += needle.size(); }
  return n;
}
static bool has(const std::string &h, const std::string &needle) { return h.find(needle) != std::string::npos; }

int main() {
  using namespace setuppage;

  SECTION("which network name a form means");
  // The bug of 2 Dec 2026: the right network picked from the list, the password pasted into the box for a typed name.
  CHECK(chooseSsid("HomeNet", "pasted-password-1") == "HomeNet");
  CHECK(chooseSsid("HomeNet", "") == "HomeNet");
  CHECK(chooseSsid("HomeNet", "   ") == "HomeNet");
  // "Other network..." chosen: the typed name, trimmed.
  CHECK(chooseSsid(OTHER_VALUE, "Cafe Guest") == "Cafe Guest");
  CHECK(chooseSsid(OTHER_VALUE, "  Cafe Guest \r\n") == "Cafe Guest");
  CHECK(chooseSsid(OTHER_VALUE, "") == "");
  CHECK(chooseSsid(OTHER_VALUE, " \t ") == "");
  // A network name from the list is used exactly as listed (a name may start or end with a space).
  CHECK(chooseSsid(" Odd Name ", "x") == " Odd Name ");
  // The empty value is the one for "Other network...", so a real name can never be mistaken for it.
  CHECK(std::string(OTHER_VALUE).empty());

  SECTION("trim");
  CHECK(trim("") == "");
  CHECK(trim("  ") == "");
  CHECK(trim("a") == "a");
  CHECK(trim(" a b ") == "a b");

  SECTION("escape");
  CHECK(escape("a&b<c>d\"e'f") == "a&amp;b&lt;c&gt;d&quot;e&#39;f");
  CHECK(escape("plain") == "plain");

  SECTION("no language is missing a string");
  for (int t = 0; t < TEXT_COUNT; t++) {
    const char *en = TEXTS[t][0];
    for (int l = 0; l < lang::COUNT; l++) {
      const char *s = TEXTS[t][l];
      CHECK(s && s[0]);
      if (!s || !en) { printf("      text %d, language %s\n", t, lang::CODES[l]); continue; }
      CHECK(text((Text)t, (lang::Id)l) == s);
      // The same placeholders as the English sentence, and as many tags.
      for (const char *key : {"{ssid}", "{name}", "{panel}"}) CHECK(count(s, key) == count(en, key));
      CHECK(count(s, "{") == count(en, "{"));
      CHECK(count(s, "<") == count(en, "<"));
      CHECK(count(s, "&") == 0);
      if (l > 0 && t != FORGOTTEN_TITLE) CHECK(std::string(s) != en);  // translated, not copied
    }
  }
  // European Portuguese, not Brazilian.
  for (int t = 0; t < TEXT_COUNT; t++)
    for (const char *br : {"senha", "Senha", "salvar", "Salvar", "tela", "celular", "você", "Você"}) CHECK(!has(TEXTS[t][(int)lang::Id::Pt], br));

  SECTION("fill");
  CHECK(fill("a {x} b {y}{x}", {{"x", "1"}, {"y", "<2>"}}) == "a 1 b &lt;2&gt;1");
  CHECK(fill("{x} {y}", {{"x", "{y}"}, {"y", "z"}}) == "{y} z");  // a value is never searched for keys
  CHECK(fill("{other} { {x", {{"x", "1"}}) == "{other} { {x");

  for (int l = 0; l < lang::COUNT; l++) {
    const lang::Id id = (lang::Id)l;
    const std::string code = lang::code(id), other = text(OTHER, id);
    printf("the pages in %s\n", lang::NAMES[l]);

    // the form with networks
    {
      std::vector<std::string> nets = {"HomeNet", "Neighbour 5G", "Café"};
      std::string h = body(id, nets, false);
      CHECK(has(h, "<option value=\"HomeNet\">HomeNet</option>"));
      CHECK(has(h, "<option value=\"Neighbour 5G\">Neighbour 5G</option>"));
      CHECK(has(h, "<option value=\"Café\">Café</option>"));
      CHECK(count(h, "<option ") == 4);                              // three networks and "Other network..."
      CHECK(count(h, "<option value=\"\">" + other + "</option>") == 1);
      // "Other network..." is the last entry, after every scanned network, and the first network is the default (nothing preselects Other).
      CHECK(h.find("value=\"HomeNet\"") < h.find("value=\"Neighbour 5G\""));
      CHECK(h.find("value=\"Café\"") < h.find("<option value=\"\">"));
      CHECK(!has(h, "selected"));
      // The fields and their names (the server reads lang, ssid, manual and pass).
      CHECK(has(h, "<form method=post action=/save><input type=hidden name=lang value=" + code + ">"));
      CHECK(has(h, "<select name=ssid id=ssid>"));
      CHECK(has(h, "name=manual id=manual maxlength=32"));
      CHECK(has(h, "type=password name=pass id=pass maxlength=63"));
      CHECK(count(h, std::string("<button type=submit>") + text(SUBMIT, id) + "</button>") == 1);
      for (Text t : {INTRO, NETWORK, OTHER_NAME, PASSWORD}) CHECK(has(h, text(t, id)));
      // The old label that invited people to type something under the list is gone.
      CHECK(!has(h, "Network not listed"));
      // The box is in the markup (no JavaScript still works); only the script hides it, and only while another network is chosen.
      CHECK(has(h, "<div id=other><label"));
      size_t script = h.find("<script>");
      CHECK(script != std::string::npos);
      CHECK(!has(h, "display:none"));
      CHECK(h.find("style.display") > script);                       // never in the static markup, only inside the script
      CHECK(has(h, "o.style.display=s.value===''?'':'none'"));
      CHECK(has(h, "s.addEventListener('change',f);f()"));
      CHECK(h.find("</form>") < script);                             // the script runs after the elements it looks up exist
      CHECK(!has(h, "style='color:#ff7a45'"));                       // no error sentence unless the last form was refused
      // The language chooser: a plain link for every language, in its own name, before the form; only this page's one is marked.
      for (int k = 0; k < lang::COUNT; k++) {
        std::string link = std::string("<a href=\"/?lang=") + lang::CODES[k] + "\" lang=" + lang::TAGS[k] + (k == l ? " aria-current=true>" : ">") + lang::NAMES[k] + "</a>";
        CHECK(count(h, link) == 1);
        CHECK(h.find(link) < h.find("<form"));
      }
      CHECK(count(h, "aria-current") == 1);
    }

    // the form without networks (the scan found none)
    {
      std::string h = body(id, {}, false);
      CHECK(count(h, "<option ") == 1);
      CHECK(has(h, "<option value=\"\">" + other + "</option>"));
      CHECK(has(h, "<div id=other>"));
    }

    // the error sentence and hostile network names
    {
      std::string h = body(id, {"a\"><script>alert(1)</script>", "Tom's & <b>Net</b>"}, true);
      CHECK(!has(h, "a\"><script>alert(1)"));
      CHECK(has(h, "<option value=\"a&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;\">a&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;</option>"));
      CHECK(has(h, "Tom&#39;s &amp; &lt;b&gt;Net&lt;/b&gt;"));
      CHECK(has(h, std::string("<p style='color:#ff7a45'>") + text(BAD_INPUT, id) + "</p>"));
      CHECK(count(h, "<script>") == 1);                              // only our script
    }

    // the whole pages
    for (const std::string &h : {setupPage(id, {"HomeNet"}, false), savedPage(id, "HomeNet", "ledmatrix"), forgottenPage(id, "ledmatrix")}) {
      CHECK(h.rfind(std::string("<!doctype html><html lang=") + lang::tag(id) + "><head><meta charset=utf-8>", 0) == 0);
      CHECK(count(h, "<title>") == 1);
      CHECK(h.size() > 14 && h.compare(h.size() - 14, 14, "</body></html>") == 0);
      CHECK(!has(h, "{ssid}") && !has(h, "{name}") && !has(h, "{panel}"));
    }
    {
      std::string h = savedPage(id, "<i>{name}</i>", "kitchen");
      CHECK(has(h, "<b>&lt;i&gt;{name}&lt;/i&gt;</b>"));             // escaped, and not filled in a second time
      CHECK(has(h, "<code>http://kitchen.local</code>"));
      CHECK(has(h, escape(panelstr::get(id, panelstr::Key::Nowifi_1))));  // the panel's own words
      CHECK(has(h, std::string("<h1>") + text(SAVED, id) + "</h1>"));
    }
    CHECK(has(forgottenPage(id, "kitchen"), "<b>kitchen</b>"));
  }

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
