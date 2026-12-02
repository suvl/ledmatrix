// The setup page's form (the Wi-Fi network choice shown on the display's own setup network), and which network name a submitted form
// means. Pure C++ with no Arduino includes, like devicename.h, so the laptop tests build it (tools/test_setuppage.cpp).
//
// Why it is its own file: on 2 Dec 2026 the owner, setting up a display, chose the right network in the list, then pasted the
// password into the box "Network not listed? Type its name" (it sat right under the list and was always visible) and pressed the
// button. The old code used the typed name whenever that box was not empty, so the display saved the password as the network name.
// Now the list ends with "Other network..." and the box for a typed name is shown only while that entry is chosen; and whatever the
// page does, the server uses the typed name only when "Other network..." was chosen (chooseSsid), so a stray value in the hidden box
// can never win over a network that was picked from the list.
//
// Without JavaScript (an unusual captive-portal browser) the box simply stays visible and is labelled as the "Other network" box, and
// the server rule above still decides what is used.
#pragma once
#include <string>
#include <vector>

namespace setuppage {

constexpr size_t MAX_SSID = 32;  // bytes: the longest Wi-Fi network name
constexpr size_t MAX_PASS = 63;  // the longest WPA password (a longer string is a different kind of key)

// The value of the list entry that means "a network that is not in the list". A real network name is never empty (the scan skips
// hidden networks, which report an empty name), so the empty string cannot collide with one.
constexpr const char *OTHER_VALUE = "";

inline std::string escape(const std::string &s) {
  std::string o;
  for (char c : s) {
    switch (c) {
      case '&': o += "&amp;"; break;
      case '<': o += "&lt;"; break;
      case '>': o += "&gt;"; break;
      case '"': o += "&quot;"; break;
      case '\'': o += "&#39;"; break;
      default: o += c;
    }
  }
  return o;
}

inline std::string trim(const std::string &s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
  return s.substr(a, b - a);
}

// The network name a submitted form means. `selected` is the value of the list (OTHER_VALUE when "Other network..." was chosen),
// `typed` the text of the box. The typed name counts only for "Other network..." (and is trimmed then); a name picked from the list is
// used exactly as the list gave it. Empty means nothing usable was given.
inline std::string chooseSsid(const std::string &selected, const std::string &typed) {
  if (selected != OTHER_VALUE) return selected;
  return trim(typed);
}

// The part of the setup page between the page's start and end: heading, the optional error sentence, the form and the small script
// that shows the box for a typed name only while "Other network..." is chosen. `ssids` are the scanned networks, strongest first.
inline std::string body(const std::vector<std::string> &ssids, const std::string &error) {
  std::string h = "<h1>ledmatrix</h1><p>Choose the Wi-Fi network this display should use.</p>";
  if (!error.empty()) h += "<p style='color:#ff7a45'>" + escape(error) + "</p>";
  h += "<form method=post action=/save><label for=ssid>Network</label><select name=ssid id=ssid>";
  for (const std::string &s : ssids) h += "<option value=\"" + escape(s) + "\">" + escape(s) + "</option>";
  h += "<option value=\"";
  h += OTHER_VALUE;
  h += "\">Other network...</option></select>";
  // Visible in the markup (so it works without JavaScript); the script below hides it unless "Other network..." is chosen.
  h += "<div id=other><label for=manual>Other network: type its name</label>"
       "<input name=manual id=manual maxlength=32 autocapitalize=off autocorrect=off></div>"
       "<label for=pass>Password</label><input type=password name=pass id=pass maxlength=63 autocomplete=off>"
       "<button type=submit>Save and connect</button></form>"
       "<script>(function(){var s=document.getElementById('ssid'),o=document.getElementById('other');"
       "function f(){o.style.display=s.value===''?'':'none'}s.addEventListener('change',f);f()})()</script>";
  return h;
}

}  // namespace setuppage
