const FONTS = __FONTS__;
// The panel's texts, {en: {key: text}, pt: ..., fr: ...}, and its letters beyond ASCII: glyphs {char: 5 columns}
// for the 6x8 font, small {char: [w, h, advance, x offset, y offset, rows]} for the 4x6 font (shared/panel_strings.json and panel_glyphs.json).
const PANEL = __PANEL_STRINGS__;
// The panel's text for a key, in the language of state.lang (the firmware's panelstr::get).
const accented = s => [...s].some(ch => ch.charCodeAt(0) > 127);  // such a text also uses the row above the 4x6 letters
function tr(key) { return (PANEL.texts[state.lang] || PANEL.texts.en)[key]; }
const W = 64, H = 32, S = 8;

/* ---------- framebuffer and fonts ---------- */
class FB {
  constructor() { this.d = new Uint8Array(W * H * 3); }
  clear() { this.d.fill(0); }
  px(x, y, c) {
    x = Math.round(x); y = Math.round(y);
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    const i = (y * W + x) * 3; this.d[i] = c[0]; this.d[i + 1] = c[1]; this.d[i + 2] = c[2];
  }
  rect(x, y, w, h, c) { for (let i = 0; i < w; i++) { this.px(x + i, y, c); this.px(x + i, y + h - 1, c); } for (let j = 0; j < h; j++) { this.px(x, y + j, c); this.px(x + w - 1, y + j, c); } }
  fill(x, y, w, h, c) { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) this.px(x + i, y + j, c); }
}
const WHITE = [255, 255, 255], AMBER = [255, 176, 0], BLUE = [40, 110, 255], GREEN = [0, 220, 90], RED = [255, 40, 40], GREY = [130, 130, 140], CYAN = [0, 200, 230];

function glcdCode(ch) { return ch === '°' ? 248 : ch.charCodeAt(0) & 255; }
function w6(s, size) { return s.length * 6 * (size || 1); }
// Pixel width of a 4x6 string, as the panel's ttWidth(): every glyph's advance, minus the empty column after the last glyph
// (a trailing degree ring keeps its gap there, like the panel).
function wTT(s) { let w = 0; for (const ch of s) { const own = PANEL.small[ch], g = FONTS.tt.glyphs[ch.charCodeAt(0)]; w += own ? own[2] : g ? g[3] : 4; } return s.length && s[s.length - 1] !== '°' ? w - 1 : w; }
function drawGlcd(fb, x, y, s, c, size) {
  size = size || 1;
  for (const ch of s) {
    const code = glcdCode(ch), own = PANEL.glyphs[ch];  // letters beyond ASCII come from the table the firmware uses too
    for (let col = 0; col < 5; col++) {
      const b = own ? own[col] : FONTS.glcd[code * 5 + col];
      for (let row = 0; row < 8; row++) if (b & (1 << row)) fb.fill(x + col * size, y + row * size, size, size, c);
    }
    x += 6 * size;
  }
}
function drawTT(fb, x, base, s, c) {
  for (const ch of s) {
    const own = PANEL.small[ch], g = FONTS.tt.glyphs[ch.charCodeAt(0)];
    if (own) {
      const [w, h, adv, xo, yo, rows] = own;
      for (let yy = 0; yy < h; yy++) for (let xx = 0; xx < w; xx++) if (rows[yy] & (0x80 >> xx)) fb.px(x + xo + xx, base + yo + yy, c);
      x += adv; continue;
    }
    if (!g) { x += 4; continue; }
    const [off, w, h, adv, xo, yo] = g; let bit = 0;
    for (let yy = 0; yy < h; yy++) for (let xx = 0; xx < w; xx++) {
      if (FONTS.tt.bitmaps[off + (bit >> 3)] & (0x80 >> (bit & 7))) fb.px(x + xo + xx, base + yo + yy, c);
      bit++;
    }
    x += adv;
  }
}
// Draw text that must fit maxW; cut it like the panel would and report it.
function T6(fb, ctx, x, y, s, c, maxW, size) {
  size = size || 1; let t = s;
  while (t.length && w6(t, size) > maxW) t = t.slice(0, -1);
  if (t !== s) ctx.warn('"' + s + '" cut to "' + t + '"');
  drawGlcd(fb, x, y, t, c, size); return t;
}
function TT(fb, ctx, x, base, s, c, maxW) {
  let t = s;
  while (t.length && wTT(t) > maxW) t = t.slice(0, -1);
  if (t !== s) ctx.warn('"' + s + '" cut to "' + t + '"');
  drawTT(fb, x, base, t, c); return t;
}
function centerX(w) { return Math.max(0, Math.floor((W - w) / 2)); }
// The 4x6 font at an integer scale n, like the panel's matrix.setTextSize(n): every font pixel becomes n x n, advances grow n times.
// wTTn is the ink width the panel gets from getTextBounds: the right edge of the furthest glyph box.
function wTTn(s, n) {
  let x = 0, right = 0;
  for (const ch of s) { const g = FONTS.tt.glyphs[ch.charCodeAt(0)]; if (!g) { x += 4 * n; continue; } right = Math.max(right, x + (g[4] + g[1]) * n); x += g[3] * n; }
  return right;
}
function drawTTn(fb, x, base, s, c, n) {
  for (const ch of s) {
    const g = FONTS.tt.glyphs[ch.charCodeAt(0)];
    if (!g) { x += 4 * n; continue; }
    const [off, w, h, adv, xo, yo] = g; let bit = 0;
    for (let yy = 0; yy < h; yy++) for (let xx = 0; xx < w; xx++) {
      if (FONTS.tt.bitmaps[off + (bit >> 3)] & (0x80 >> (bit & 7))) fb.fill(x + (xo + xx) * n, base + (yo + yy) * n, n, n, c);
      bit++;
    }
    x += adv * n;
  }
}

/* ---------- placeholder art ---------- */
function logo(fb, x, y, kind) {
  for (let j = 0; j < 16; j++) for (let i = 0; i < 16; i++) {
    const dx = i - 7.5, dy = j - 7.5, r = Math.hypot(dx, dy);
    if (r > 7.6) continue;
    let c = null;
    if (kind === 'roundel') {
      const band = 7.5 + 3.2 * Math.sin((i - 7.5) / 7.5 * Math.PI * 0.9);
      c = Math.abs(j - band) < 1.6 ? [235, 235, 245] : (j < band ? [30, 90, 255] : [230, 60, 60]);
    } else if (kind === 'stripes') {
      const k = Math.floor((i + j) / 3) % 3; c = [[235, 60, 60], [235, 235, 245], [40, 90, 220]][k];
    } else if (kind === 'orb') {
      c = (Math.abs(r - 3) < 0.7 || Math.abs(r - 6) < 0.7 || j === 8 || i === 8) ? [190, 205, 255] : [30, 70, 220];
    } else {
      const mer = Math.abs(Math.abs(dx) - 4 * Math.sqrt(Math.max(0, 1 - (dy / 7.5) ** 2))) < 0.7;
      c = (r > 6.6 || mer || Math.abs(dy) < 0.6 || Math.abs(dy - 4) < 0.5 || Math.abs(dy + 4) < 0.5) ? [90, 160, 255] : [10, 40, 140];
    }
    fb.px(x + i, y + j, c);
  }
}
function wxIcon(fb, x, y, kind, s) {
  const k = s || 16, cx = x + k / 2 - 0.5, cy = y + k / 2 - 0.5;
  const sun = (r, col) => { for (let j = -k; j <= k; j++) for (let i = -k; i <= k; i++) if (Math.hypot(i, j) <= r) fb.px(cx + i, cy + j, col); };
  const cloud = (ox, oy, sc, col) => { [[-3, 1, 3], [0, -1, 4], [3, 1, 3], [0, 2, 3]].forEach(([a, b, r]) => { for (let j = -5; j <= 5; j++) for (let i = -6; i <= 6; i++) if (Math.hypot(i - a * sc, j - b * sc) <= r * sc) fb.px(cx + ox + i, cy + oy + j, col); }); };
  const sc = k / 16;
  if (kind === 'sun') {
    sun(3.2 * sc * 1.4, [255, 200, 0]);
    for (let a = 0; a < 8; a++) { const ang = a * Math.PI / 4; for (let r = 5.6 * sc; r < 7.6 * sc; r += 0.5) fb.px(cx + Math.cos(ang) * r, cy + Math.sin(ang) * r, [255, 170, 0]); }
  } else if (kind === 'part') {
    sun(2.6 * sc * 1.4, [255, 200, 0]); cloud(2 * sc, 2 * sc, 0.8 * sc, [200, 210, 225]);
  } else if (kind === 'cloud') {
    cloud(0, 0, 1 * sc, [190, 200, 215]);
  } else {
    cloud(0, -2 * sc, 0.9 * sc, [150, 160, 180]);
    for (let d = -1; d <= 1; d++) { fb.px(cx + d * 4 * sc, cy + 5 * sc, [60, 150, 255]); fb.px(cx + d * 4 * sc - 1, cy + 7 * sc, [60, 150, 255]); }
  }
}

/* ---------- example data ---------- */
const FLIGHTS = [
  { chip: 'Korean · LAX-ICN', air: 'Korean', route: 'LAX-ICN', type: '747-8', from: 'Los Angeles Intl', to: 'Seoul Incheon', alt: '34012ft', spd: '540mph', trk: '294°', vr: '+0ft/s', logo: 'roundel' },
  { chip: 'American · DCA-ORD', air: 'American', route: 'DCA-ORD', type: 'E75L', from: 'Washington Reagan', to: "Chicago O'Hare", alt: '9870ft', spd: '330kts', trk: '305°', vr: '+1ft/s', logo: 'stripes' },
  { chip: 'United · GUA-LAX', air: 'United', route: 'GUA-LAX', type: '737 MAX 8', from: 'Guatemala Aurora', to: 'Los Angeles Intl', alt: '9812ft', spd: '367mph', trk: '279°', vr: '-7ft/s', logo: 'orb' },
  { chip: 'Pan Am · JFK>SEA', air: 'PAN AM', route: 'JFK>SEA', type: 'B787-8', from: 'John F Kennedy Intl', to: 'Seattle Tacoma Intl', alt: '12240ft', spd: '380mph', trk: '301°', vr: '+9ft/s', logo: 'globe' },
];
// Example weather the three weather layouts show (same values as the panel's demo weather). loc null is the example place, '' is no place.
const WX = { loc: null, temp: '18', hi: '21', lo: '12', pop: '10', icon: 'part', cols: [['21h', 'part', '18'], ['00h', 'sun', '21'], ['03h', 'rain', '15']] };
const headline = i => tr('news_' + (i % 3 + 1));  // the example headlines
const state = { lang: 'en', flight: 0, style: 'dots', bright: 1, paused: false };
// The display name (the Display name setting, up to 24 characters of a-z, 0-9 and hyphens): the display is reached at <name>.local and its
// setup Wi-Fi has the same name. The Connected screen and the problem message show "<name>.local" (screens.cpp portalHost): a long one is
// cut by TT() like any text. The setup screen shows the name as the network name (screens.cpp setupScreen).
const DEVICE = { name: 'ledmatrix' };
const portalHost = () => DEVICE.name + '.local';

/* ---------- screen drawings ---------- */
const flightA = (fb, t, ctx) => {
  const f = FLIGHTS[state.flight];
  logo(fb, 1, 0, f.logo);
  T6(fb, ctx, 19, 1, f.air, WHITE, 44);
  T6(fb, ctx, 19, 9, f.route, CYAN, 44);
  T6(fb, ctx, 1, 17, f.type, AMBER, 62);
  TT(fb, ctx, 1, 30, f.alt + ' ' + f.spd, GREY, 62);
};
const flightB = (fb, t, ctx) => {
  const f = FLIGHTS[state.flight];
  logo(fb, 1, 0, f.logo);
  T6(fb, ctx, 19, 1, f.air, WHITE, 44);
  T6(fb, ctx, 19, 9, f.route, CYAN, 44);
  TT(fb, ctx, 1, 23, f.type, AMBER, 62);
  // Portuguese and French leave "para" / "vers" out when the line does not fit with it, so the place gets all of it (screens.cpp flightB).
  const line = tr('flight_to') + ' ' + f.to;
  TT(fb, ctx, 1, 30, state.lang === 'en' || wTT(line) <= 62 ? line : f.to, GREY, 62);
};
const flightC = (fb, t, ctx) => {
  const f = FLIGHTS[state.flight];
  T6(fb, ctx, 2, 0, f.air, WHITE, 60);
  T6(fb, ctx, 2, 8, f.route, CYAN, 60);
  TT(fb, ctx, 2, 20, f.type, AMBER, 60);
  TT(fb, ctx, 2, 26, f.alt + ' ' + f.spd, GREY, 60);
  TT(fb, ctx, 2, 31, f.trk + ' ' + f.vr, GREY, 60);
};
const wxText = () => tr('wx_' + WX.icon);
// High, low and chance of rain. Labels that do not fit next to very cold values and 100 % make way for plain "high/low".
const wxLine = () => {
  const pop = WX.pop === '' ? '' : ' ' + WX.pop + '%', line = tr('wx_high') + WX.hi + ' ' + tr('wx_low') + WX.lo + pop;
  return wTT(line) <= 60 ? line : WX.hi + '/' + WX.lo + pop;
};
const wxA = (fb, t, ctx) => {
  wxIcon(fb, 1, 2, WX.icon, 16);
  // -10 and colder: three characters of 12 px do not fit beside the icon, so the minus is a short bar and the rest moves 3 px right.
  const cold = /^-..$/.test(WX.temp), temp = cold ? WX.temp.slice(1) : WX.temp, shift = cold ? 3 : 0;
  if (cold) fb.fill(18, 9, 4, 2, WHITE);
  T6(fb, ctx, (temp.length === 1 ? 27 : 21) + shift, 3, temp, WHITE, 26, 2); drawGlcd(fb, 45 + shift, 3, '°', WHITE, 1); drawGlcd(fb, 51 + shift, 3, 'C', WHITE, 1);
  TT(fb, ctx, 2, 25, wxText(), AMBER, 60);
  TT(fb, ctx, 2, 31, wxLine(), GREY, 60);
};
const wxB = (fb, t, ctx) => {
  const big = WX.temp + '°C';
  TT(fb, ctx, 2, 7, WX.loc === null ? tr('wx_home') : (WX.loc || tr('wx_weather')).toUpperCase(), AMBER, 60);
  T6(fb, ctx, centerX(w6(big, 2)), accented(wxText()) ? 9 : 10, big, WHITE, 62, 2);
  TT(fb, ctx, centerX(wTT(wxText())), 30, wxText(), GREY, 62);  // baseline 30: a 'y' descender reaches the baseline row, row 31 stays black
};
const wxC = (fb, t, ctx) => {
  WX.cols.forEach(([lab, ic, tmp], i) => {
    const x0 = 2 + i * 21;  // each column is 19 px wide, so the last one ends at x=62
    TT(fb, ctx, x0 + Math.floor((19 - wTT(lab)) / 2), 7, lab, AMBER, 19);
    wxIcon(fb, x0 + 3, 10, ic, 12);
    TT(fb, ctx, x0 + Math.floor((19 - wTT(tmp + '°')) / 2), 29, tmp + '°', WHITE, 19);
  });
};
const newsA = (fb, t, ctx) => {
  const h = headline(Math.floor(t / 14));
  fb.fill(0, 0, W, 8, [0, 40, 90]); TT(fb, ctx, 2, 6, tr('news'), WHITE, 60);
  const wpx = w6(h, 1), x = W - ((t % 14) / 14) * (W + wpx);
  drawGlcd(fb, Math.round(x), 16, h, AMBER, 1);
  fb.fill(0, 0, 1, H, [0, 0, 0]);
};
const wrap = (s, maxChars) => { const out = []; let cur = ''; s.split(' ').forEach(w => { if ((cur + ' ' + w).trim().length > maxChars) { out.push(cur); cur = w; } else cur = (cur + ' ' + w).trim(); }); out.push(cur); return out; };
const newsB = (fb, t, ctx) => {
  const h = headline(Math.floor(t / 4));
  TT(fb, ctx, 2, 6, tr('news'), BLUE, 60);
  wrap(h, 15).slice(0, 4).forEach((l, i) => TT(fb, ctx, 2, 13 + i * 6, l, WHITE, 62));
};
const idleA = (fb, t, ctx) => {
  const d = new Date(), hh = String(d.getHours()).padStart(2, '0'), mm = String(d.getMinutes()).padStart(2, '0');
  const colon = Math.floor(t * 2) % 2 === 0 ? ':' : ' ';
  const s = hh + colon + mm;
  T6(fb, ctx, centerX(w6(s, 2)), 4, s, WHITE, 64, 2);
  const day = String(d.getDate()).padStart(state.lang === 'en' ? 2 : 1, '0');  // Portuguese and French write 5 NOV, not 05 NOV
  const date = tr('day_' + d.getDay()) + ' ' + day + ' ' + tr('month_' + d.getMonth());
  TT(fb, ctx, centerX(wTT(date)), 29, date, GREY, 62);
};
const idleB = (fb, t, ctx) => {
  TT(fb, ctx, centerX(wTT(tr('draft_no_flights'))), 6, tr('draft_no_flights'), GREY, 62);
  const cx = 31.5, cy = 20, R = 10, ang = (t * 1.4) % (Math.PI * 2);
  for (let a = 0; a < 40; a++) { const aa = ang - a * 0.05, br = Math.max(0, 1 - a / 40); for (let r = 1; r <= R; r++) fb.px(cx + Math.cos(aa) * r, cy + Math.sin(aa) * r, [0, 120 * br, 40 * br]); }
  for (let a = 0; a < 40; a++) fb.px(cx + Math.cos(a / 40 * 6.283) * R, cy + Math.sin(a / 40 * 6.283) * R, [20, 60, 30]);
  fb.px(cx, cy, GREEN);
};
const idleC = (fb, t) => {
  for (let i = 0; i < 3; i++) { const v = 0.35 + 0.65 * Math.max(0, Math.sin(t * 2.5 - i * 0.9)); fb.fill(24 + i * 8, 15, 3, 3, [255 * v, 176 * v, 0]); }
};
const setupA = (fb, t, ctx) => {
  TT(fb, ctx, 2, 6, tr('draft_setup'), AMBER, 62);
  TT(fb, ctx, 2, 14, 'WIFI ' + DEVICE.name, WHITE, 62);
  TT(fb, ctx, 2, 21, tr('draft_pass') + ' 7K3PQ9XM', WHITE, 62);
  TT(fb, ctx, 2, 28, tr('draft_open') + ' 192.168.4.1', CYAN, 62);
};
// The layout in use (screens.cpp setupScreen). A network name of up to 10 characters is drawn big; a longer one in the 4x6 font on up to two
// lines of 15 characters, so the whole name (up to 24) can be read, and the rest moves down a little.
const setupB = (fb, t, ctx) => {
  const ssid = DEVICE.name;
  if (ssid.length <= 10) {
    T6(fb, ctx, 2, 0, ssid, AMBER, 62);
    TT(fb, ctx, 2, 14, tr('setup_password'), GREY, 62);
    T6(fb, ctx, 2, 16, '7K3PQ9XM', WHITE, 62);
    TT(fb, ctx, 2, 30, '192.168.4.1', CYAN, 62);
  } else {
    TT(fb, ctx, 2, 5, ssid.slice(0, 15), AMBER, 62);
    if (ssid.length > 15) TT(fb, ctx, 2, 11, ssid.slice(15, 30), AMBER, 62);
    TT(fb, ctx, 2, 18, tr('setup_password'), GREY, 62);
    T6(fb, ctx, 2, 19, '7K3PQ9XM', WHITE, 62);
    TT(fb, ctx, 2, 31, '192.168.4.1', CYAN, 62);
  }
};
const boot = (fb, t, ctx) => {
  T6(fb, ctx, centerX(w6('ledmatrix', 1)), 7, 'ledmatrix', WHITE, 62);
  const dots = '.'.repeat(1 + Math.floor(t * 2) % 3);
  TT(fb, ctx, centerX(wTT(tr('connecting'))) + 1, 24, tr('connecting') + dots, GREY, 50);
};
const connected = (fb, t, ctx) => {
  TT(fb, ctx, 2, 8, tr('wifi_ok'), GREEN, 60); TT(fb, ctx, 2, 16, '192.168.1.100', WHITE, 62); TT(fb, ctx, 2, 24, portalHost(), CYAN, 62);
};
// The message that points to the portal after an hour of failure (screens.cpp problemScreen). Named problemMsg because the
// portal page shares this scope and lists problems of its own.
const problemMsg = (fb, t, ctx) => {
  T6(fb, ctx, 2, 1, tr('problem_1'), AMBER, 62);
  TT(fb, ctx, 2, 15, tr('problem_2'), WHITE, 60);
  TT(fb, ctx, 2, 22, tr('problem_3'), GREY, 60);
  TT(fb, ctx, 2, 29, portalHost(), CYAN, 60);
};
// The two firmware-update screens (screens.cpp updateCodeScreen and updateProgressScreen). They are drawn instead of the normal
// screens, never dimmed or drifted, so they may use column 63 and row 31 (the countdown bar uses row 31). UPD is the panel's
// UpdateView, with an example in it: a code with 150 s left, then a download of 0.10.1 at 42 %.
const UPD = { code: '012345', secondsLeft: 150, version: '0.10.1', percent: 42, line: 'upd_downloading' };  // line: the key of a text
const UPDATE_CODE_SECONDS = 180;  // how long a code is valid: the countdown bar's full length
const clampN = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
// The title of both screens: in the 6x8 font when it has at most 6 letters, else in the 4x6 font. Returns whether it is small.
const updateTitle = (fb, ctx) => {
  const s = tr('upd_title'), small = s.length > 6;
  if (small) TT(fb, ctx, 2, 6, s, AMBER, 44); else T6(fb, ctx, 2, 0, s, AMBER, 36);
  return small;
};
const updateCode = (fb, t, ctx) => {
  updateTitle(fb, ctx);
  const left = clampN(UPD.secondsLeft, 0, 5999), clockText = Math.floor(left / 60) + ':' + String(left % 60).padStart(2, '0');
  TT(fb, ctx, 62 - wTT(clockText), 6, clockText, left <= 30 ? RED : GREY, 30);  // m:ss, its last pixel in column 61
  const a = UPD.code.slice(0, 3), b = UPD.code.slice(3), gap = b.length ? 6 : 0;  // six digits: two groups of three
  const wa = wTTn(a, 2), x0 = centerX(wa + gap + (b.length ? wTTn(b, 2) : 0));
  drawTTn(fb, x0, 19, a, WHITE, 2);
  if (b.length) drawTTn(fb, x0 + wa + gap, 19, b, WHITE, 2);
  TT(fb, ctx, centerX(wTT(tr('upd_type'))), 27, tr('upd_type'), GREY, 62);
  fb.fill(2, H - 1, 60, 1, [40, 40, 50]);
  const fill = Math.floor(clampN(left, 0, UPDATE_CODE_SECONDS) * 60 / UPDATE_CODE_SECONDS);
  if (fill > 0) fb.fill(2, H - 1, fill, 1, left <= 30 ? RED : AMBER);
};
const updateProgress = (fb, t, ctx) => {
  const pct = clampN(UPD.percent, 0, 100), p = pct + '%', line = tr(UPD.line);
  if (updateTitle(fb, ctx)) TT(fb, ctx, 62 - wTT(p), 6, p, WHITE, 16);  // right-aligned: its last pixel in column 61
  else T6(fb, ctx, 63 - p.length * 6, 0, p, WHITE, 26);
  let barY;
  if (UPD.version) { T6(fb, ctx, 2, 9, 'v' + UPD.version, WHITE, 60); TT(fb, ctx, 2, accented(line) ? 31 : 30, line, CYAN, 60); barY = 18; }
  else {  // an uploaded file of unknown version: the status word takes the number's place, in the small font when it is long
    if (line.length <= 10) T6(fb, ctx, 2, 10, line, WHITE, 60); else TT(fb, ctx, 2, 16, line, WHITE, 60);
    barY = 20;
  }
  fb.rect(2, barY, 60, 6, GREY);
  const fill = Math.floor(pct * 58 / 100);
  if (fill > 0) fb.fill(3, barY + 1, fill, 4, GREEN);
};
const nowifi = (fb, t, ctx) => {
  for (let i = 0; i < 12; i++) { fb.px(3 + i, 9 + i, RED); fb.px(14 - i, 9 + i, RED); fb.px(4 + i, 9 + i, RED); fb.px(13 - i, 9 + i, RED); }
  TT(fb, ctx, 20, 10, tr('nowifi_1'), RED, 44); TT(fb, ctx, 20, 17, tr('nowifi_2'), WHITE, 44); TT(fb, ctx, 20, 24, tr('nowifi_3'), GREY, 44);
};
