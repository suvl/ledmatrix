// Host test for arduino/ledmatrix/setuppage.h (the setup page's Wi-Fi form and which network name a submitted form means).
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

  SECTION("the form with networks");
  {
    std::vector<std::string> nets = {"HomeNet", "Neighbour 5G"};
    std::string h = body(nets, "");
    CHECK(has(h, "<option value=\"HomeNet\">HomeNet</option>"));
    CHECK(has(h, "<option value=\"Neighbour 5G\">Neighbour 5G</option>"));
    CHECK(count(h, "<option ") == 3);                              // two networks and "Other network..."
    CHECK(count(h, "<option value=\"\">Other network...</option>") == 1);
    // "Other network..." is the last entry, after every scanned network, and the first network is the default (nothing preselects Other).
    CHECK(h.find("value=\"HomeNet\"") < h.find("value=\"Neighbour 5G\""));
    CHECK(h.find("value=\"Neighbour 5G\"") < h.find("Other network..."));
    CHECK(!has(h, "selected"));
    // The fields and their names (the server reads ssid, manual and pass).
    CHECK(has(h, "<select name=ssid id=ssid>"));
    CHECK(has(h, "name=manual id=manual maxlength=32"));
    CHECK(has(h, "type=password name=pass id=pass maxlength=63"));
    CHECK(has(h, "<form method=post action=/save>"));
    CHECK(count(h, "<button type=submit>Save and connect</button>") == 1);
    // The old label that invited people to type something under the list is gone.
    CHECK(!has(h, "Network not listed"));
    CHECK(has(h, "Other network: type its name"));
    // The box is in the markup (no JavaScript still works); only the script hides it, and only while another network is chosen.
    CHECK(has(h, "<div id=other>"));
    CHECK(!has(h, "hidden"));
    size_t script = h.find("<script>");
    CHECK(script != std::string::npos);
    CHECK(h.find("display:none") > script);                        // never in the static markup, only inside the script
    CHECK(has(h, "o.style.display=s.value===''?'':'none'"));
    CHECK(has(h, "s.addEventListener('change',f);f()"));
    CHECK(h.find("</form>") < script);                             // the script runs after the elements it looks up exist
    CHECK(!has(h, "style='color:#ff7a45'"));                       // no error sentence unless one is given
  }

  SECTION("the form without networks (the scan found none)");
  {
    std::string h = body({}, "");
    CHECK(count(h, "<option ") == 1);
    CHECK(has(h, "<option value=\"\">Other network...</option>"));
    CHECK(has(h, "<div id=other>"));
  }

  SECTION("an error sentence and hostile network names");
  {
    std::string h = body({"a\"><script>alert(1)</script>", "Tom's & <b>Net</b>"}, "Enter <a> name & a \"password\".");
    CHECK(!has(h, "a\"><script>alert(1)"));
    CHECK(has(h, "<option value=\"a&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;\">a&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;</option>"));
    CHECK(has(h, "Tom&#39;s &amp; &lt;b&gt;Net&lt;/b&gt;"));
    CHECK(has(h, "<p style='color:#ff7a45'>Enter &lt;a&gt; name &amp; a &quot;password&quot;.</p>"));
    CHECK(count(h, "<script>") == 1);                              // only our script
  }

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
