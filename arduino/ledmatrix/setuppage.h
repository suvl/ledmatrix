// The pages the firmware itself serves, in every language of lang.h (the setup page on the display's own setup network, "Saved" and
// "Forgotten"), and which network name a submitted setup form means. Pure C++ with no Arduino includes, like devicename.h, so the laptop tests build it (tools/test_setuppage.cpp).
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
#include <utility>
#include <vector>

#include "lang.h"
#include "panel_strings.h"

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

// ---- the words -------------------------------------------------------------------------------------------------
// Every sentence of the pages the firmware itself serves, one row for each, in the order of lang::Id: English, European Portuguese,
// French. They are HTML and are not escaped again, so a row must not hold a bare & or <. {ssid}, {name} and {panel} are filled in by
// fill(). \u00a0 is the no-break space French puts before a colon and inside guillemets.
enum Text {
  SETUP_TITLE, LANGUAGE, INTRO, NETWORK, OTHER, OTHER_NAME, PASSWORD, SUBMIT, BAD_INPUT,
  SAVED_TITLE, SAVED, SAVED_TEXT, FORGOTTEN_TITLE, FORGOTTEN, FORGOTTEN_TEXT, TEXT_COUNT
};

constexpr const char *TEXTS[TEXT_COUNT][lang::COUNT] = {
    /* SETUP_TITLE */ {"ledmatrix setup", "Configurar o ledmatrix", "Configuration de ledmatrix"},
    /* LANGUAGE */ {"Language", "Idioma", "Langue"},
    /* INTRO */
    {"Choose the Wi-Fi network this display should use.",
     "Escolha a rede Wi-Fi que este ecrã deve usar.",
     "Choisissez le réseau Wi-Fi que cet afficheur doit utiliser."},
    /* NETWORK */ {"Network", "Rede", "Réseau"},
    /* OTHER */ {"Other network...", "Outra rede...", "Autre réseau..."},
    /* OTHER_NAME */
    {"Other network: type its name", "Outra rede: escreva o nome", "Autre réseau\u00a0: saisissez son nom"},
    /* PASSWORD */ {"Password", "Palavra-passe", "Mot de passe"},
    /* SUBMIT */ {"Save and connect", "Guardar e ligar", "Enregistrer et se connecter"},
    /* BAD_INPUT */
    {"Enter a network name (up to 32 characters) and a password (up to 63).",
     "Introduza o nome da rede (até 32 caracteres) e a palavra-passe (até 63).",
     "Saisissez le nom du réseau (32 caractères maximum) et le mot de passe (63 maximum)."},
    /* SAVED_TITLE */ {"ledmatrix saved", "ledmatrix: guardado", "ledmatrix\u00a0: enregistré"},
    /* SAVED */ {"Saved", "Guardado", "Enregistré"},
    /* SAVED_TEXT */
    {"The display is restarting and will join <b>{ssid}</b>. Reconnect your phone to your usual Wi-Fi, then open "
     "<code>http://{name}.local</code>. If the panel shows {panel}, hold the UP button for 5 seconds and try again.",
     "O ecrã está a reiniciar e vai ligar-se à rede <b>{ssid}</b>. Volte a ligar o telemóvel à sua rede Wi-Fi habitual e abra "
     "<code>http://{name}.local</code>. Se o painel mostrar «{panel}», mantenha o botão UP premido durante 5 segundos e tente novamente.",
     "L’afficheur redémarre et va se connecter au réseau <b>{ssid}</b>. Reconnectez votre téléphone à votre réseau Wi-Fi habituel, puis ouvrez "
     "<code>http://{name}.local</code>. Si le panneau affiche «\u00a0{panel}\u00a0», maintenez le bouton UP enfoncé pendant 5 secondes, puis réessayez."},
    /* FORGOTTEN_TITLE */ {"ledmatrix", "ledmatrix", "ledmatrix"},
    /* FORGOTTEN */ {"Forgotten", "Rede esquecida", "Réseau oublié"},
    /* FORGOTTEN_TEXT */
    {"The display is restarting in setup mode. Join the network <b>{name}</b> using the password shown on the panel.",
     "O ecrã está a reiniciar em modo de configuração. Ligue-se à rede <b>{name}</b> com a palavra-passe mostrada no painel.",
     "L’afficheur redémarre en mode configuration. Connectez-vous au réseau <b>{name}</b> avec le mot de passe affiché sur le panneau."},
};

inline const char *text(Text t, lang::Id id) { return TEXTS[t][(int)id < lang::COUNT ? (int)id : 0]; }

// `tpl` with every {key} replaced by its value, escaped. One pass over the template: a network that is called "{name}" stays "{name}".
inline std::string fill(const std::string &tpl, const std::vector<std::pair<std::string, std::string>> &values) {
  std::string o;
  for (size_t i = 0; i < tpl.size();) {
    bool found = false;
    for (const auto &v : values) {
      std::string key = "{" + v.first + "}";
      if (tpl.compare(i, key.size(), key) != 0) continue;
      o += escape(v.second);
      i += key.size();
      found = true;
      break;
    }
    if (!found) o += tpl[i++];
  }
  return o;
}

// ---- the pages -------------------------------------------------------------------------------------------------
// A whole page around `content`.
inline std::string page(lang::Id id, Text title, const std::string &content) {
  std::string h = "<!doctype html><html lang=";
  h += lang::tag(id);
  h += "><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>";
  h += text(title, id);
  h += "</title><style>body{font-family:system-ui,sans-serif;background:#0d0f12;color:#e6e8ec;margin:0;padding:20px}"
       "main{max-width:420px;margin:0 auto}h1{font-size:22px;margin:0 0 4px}p{color:#8d96a3}"
       "label{display:block;margin:16px 0 4px;font-size:14px;color:#8d96a3}"
       "input,select,button{width:100%;box-sizing:border-box;font:inherit;padding:10px;border-radius:8px;border:1px solid #232830;background:#14171c;color:#e6e8ec}"
       "button{background:#ffb000;color:#1a1300;border:0;font-weight:600;margin-top:20px;cursor:pointer}"
       "nav{display:flex;gap:8px;margin:0 0 20px}"
       "nav a{flex:1;text-align:center;padding:10px 0;border-radius:8px;border:1px solid #232830;color:#e6e8ec;text-decoration:none;font-size:14px}"
       "nav a[aria-current]{border-color:#ffb000;color:#ffb000}"
       "code{background:#14171c;padding:2px 6px;border-radius:4px}</style></head><body><main>";
  h += content;
  h += "</main></body></html>";
  return h;
}

// The language chooser: plain links to the same page, so it works without JavaScript, and the page comes back with the same scanned
// networks (net.cpp scans once, before the setup network starts). Each name is in its own language.
inline std::string chooser(lang::Id id) {
  std::string h = "<nav aria-label=\"";
  h += text(LANGUAGE, id);
  h += "\">";
  for (int i = 0; i < lang::COUNT; i++) {
    lang::Id l = (lang::Id)i;
    h += std::string("<a href=\"/?lang=") + lang::code(l) + "\" lang=" + lang::tag(l) + (l == id ? " aria-current=true>" : ">") + lang::NAMES[i] + "</a>";
  }
  return h + "</nav>";
}

// The setup page's content: the language chooser, heading, the error sentence when the last form was refused, the form and the small
// script that shows the box for a typed name only while "Other network..." is chosen. `ssids` are the scanned networks, strongest
// first. The form carries the page's language, which the server saves together with the network.
inline std::string body(lang::Id id, const std::vector<std::string> &ssids, bool badInput) {
  std::string h = chooser(id) + "<h1>ledmatrix</h1><p>" + text(INTRO, id) + "</p>";
  if (badInput) h += std::string("<p style='color:#ff7a45'>") + text(BAD_INPUT, id) + "</p>";
  h += std::string("<form method=post action=/save><input type=hidden name=lang value=") + lang::code(id) + "><label for=ssid>" + text(NETWORK, id) +
       "</label><select name=ssid id=ssid>";
  for (const std::string &s : ssids) h += "<option value=\"" + escape(s) + "\">" + escape(s) + "</option>";
  h += std::string("<option value=\"") + OTHER_VALUE + "\">" + text(OTHER, id) + "</option></select>";
  // Visible in the markup (so it works without JavaScript); the script below hides it unless "Other network..." is chosen.
  h += std::string("<div id=other><label for=manual>") + text(OTHER_NAME, id) +
       "</label><input name=manual id=manual maxlength=32 autocapitalize=off autocorrect=off></div><label for=pass>" + text(PASSWORD, id) +
       "</label><input type=password name=pass id=pass maxlength=63 autocomplete=off><button type=submit>" + text(SUBMIT, id) +
       "</button></form>"
       "<script>(function(){var s=document.getElementById('ssid'),o=document.getElementById('other');"
       "function f(){o.style.display=s.value===''?'':'none'}s.addEventListener('change',f);f()})()</script>";
  return h;
}

inline std::string setupPage(lang::Id id, const std::vector<std::string> &ssids, bool badInput) {
  return page(id, SETUP_TITLE, body(id, ssids, badInput));
}

// After the form was accepted. It quotes what the panel itself writes when it cannot join, so that text comes from the panel's own strings.
inline std::string savedPage(lang::Id id, const std::string &ssid, const std::string &deviceName) {
  return page(id, SAVED_TITLE,
              std::string("<h1>") + text(SAVED, id) + "</h1><p>" +
                  fill(text(SAVED_TEXT, id), {{"ssid", ssid}, {"name", deviceName}, {"panel", panelstr::get(id, panelstr::Key::Nowifi_1)}}) + "</p>");
}

// After the portal's "Forget this Wi-Fi network".
inline std::string forgottenPage(lang::Id id, const std::string &deviceName) {
  return page(id, FORGOTTEN_TITLE, std::string("<h1>") + text(FORGOTTEN, id) + "</h1><p>" + fill(text(FORGOTTEN_TEXT, id), {{"name", deviceName}}) + "</p>");
}

}  // namespace setuppage
