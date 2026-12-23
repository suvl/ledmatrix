// Example data for the demo screens (same values as the preview page). Replaced by live data in slice 4.
#pragma once
#include "art.h"
#include "panel_strings.h"

struct SampleFlight {
  const char *airline;
  const char *route;
  const char *type;
  const char *originName;
  const char *destName;
  const char *alt;     // e.g. "9870ft"
  const char *spdVal;  // number only, e.g. "330"
  const char *spdUnit; // "kts" or "mph"
  int trackDeg;
  const char *vr;      // e.g. "+1ft/s"
  LogoKind logo;
  const uint16_t *logoPx = nullptr;  // a real logo, when there is one
  const char *code = nullptr;       // set for live planes only: no logo then means no logo area
};

static const SampleFlight SAMPLE_FLIGHTS[] = {
  {"Korean", "LAX-ICN", "747-8", "Los Angeles Intl", "Seoul Incheon", "34012ft", "540", "mph", 294, "+0ft/s", LogoKind::Roundel},
  {"American", "DCA-ORD", "E75L", "Washington Reagan", "Chicago O'Hare", "9870ft", "330", "kts", 305, "+1ft/s", LogoKind::Stripes},
  {"United", "GUA-LAX", "737 MAX 8", "Guatemala Aurora", "Los Angeles Intl", "9812ft", "367", "mph", 279, "-7ft/s", LogoKind::Orb},
  {"PAN AM", "JFK>SEA", "B787-8", "John F Kennedy Intl", "Seattle Tacoma Intl", "12240ft", "380", "mph", 301, "+9ft/s", LogoKind::Globe},
};
static const int SAMPLE_FLIGHT_COUNT = sizeof(SAMPLE_FLIGHTS) / sizeof(SAMPLE_FLIGHTS[0]);

// The example headlines are texts of the panel, one set per language (shared/panel_strings.json).
static const panelstr::Key SAMPLE_HEADLINES[] = {panelstr::Key::News_1, panelstr::Key::News_2, panelstr::Key::News_3};
static const int SAMPLE_HEADLINE_COUNT = sizeof(SAMPLE_HEADLINES) / sizeof(SAMPLE_HEADLINES[0]);
