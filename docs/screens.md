# Screens and features: what the display can show

This page is the picture book. It shows every screen the display can draw, how to switch each one on, and which one wins when several want the panel. For how to set things up see [install.md](install.md); for running a display day to day, and for what each portal section does, see [operations.md](operations.md).

*Label: the pictures were drawn by `tools/make_screen_images.py` at the panel's real size, 64 × 32 LEDs, shown as LED dots. The Christmas scenes come from the firmware's own scene code (`arduino/ledmatrix/xmascore.h`) compiled on a computer; the other screens come from the preview page (`preview/index.html`). All text, flights and numbers in them are made-up examples. No picture here is a photograph, and airline logos are not part of this repository (the flight pictures show a placeholder logo). The planes, weather, headline, clock and status screens were checked by the author on a real display while building the project (see the README, "Status and honesty"); what was looked at for Christmas mode is stated in its section.*

**Contents**

- [Which screen is on the panel now](#which-screen-is-on-the-panel-now)
- [Planes](#planes)
- [Weather](#weather)
- [Headlines](#headlines)
- [Clock and the quiet screen](#clock-and-the-quiet-screen)
- [Christmas mode](#christmas-mode)
- [Setup, status and update screens](#setup-status-and-update-screens)
- [What panel protection does to a picture](#what-panel-protection-does-to-a-picture)
- [The whole feature list](#the-whole-feature-list)
- [Make the pictures again](#make-the-pictures-again)

## Which screen is on the panel now

The display shows one picture at a time. With live data, **a plane always comes first**, then the rest in this order:

| Mode | Order of priority (highest first) |
| --- | --- |
| Normal (the default) | a new **plane**, then a new **headline**, then **weather**, then the **clock** or a black screen |
| **Christmas mode** switched on | a new **plane**, then the thirteen **Christmas scenes**, one after the other. Weather, headlines and the clock are not shown |

Two rules keep the choice simple:

- In Christmas mode only two things can be on together: **flights** and **Christmas**. The portal greys out the weather and headline switches, the headline topics and language, the swap between weather and clock, and the weather, headline and idle layouts. The values you saved for them are kept and come back when you switch Christmas off.
- A plane is never cut short. A headline is shown for its turn and then makes way. Everything else gives way to whatever comes first in the table.

With no service address saved, the display shows **example screens** (the made-up data in the pictures below) so you can see everything before the service runs.

## Planes

When a plane that has not been shown in the last 30 minutes comes into your radius, the display shows its card for the number of seconds set under "Show each new plane for" (10 by default). The card has the airline, the route, the aircraft type, and the height and speed. There are three layouts; you pick one in the portal under "Layouts".

| Layout A | Layout B | Layout C |
| --- | --- | --- |
| ![Flight layout A](images/screens/flight-a.png) | ![Flight layout B](images/screens/flight-b.png) | ![Flight layout C](images/screens/flight-c.png) |
| Logo, three lines of text, the aircraft and a strip with height and speed. | Logo, three lines and the destination's name. | No logo; the whole panel is telemetry. |

The airline logo is a small 16 × 16 picture the service sends if it has one for that airline; without one the card still draws. "Cycle every plane in range" (off by default) shows every plane in range in turn instead of only new ones.

## Weather

Weather shows when nothing more urgent is on. Data comes from IPMA in Portugal and from Open-Meteo everywhere else. There are three layouts.

| Layout A | Layout B | Layout C |
| --- | --- | --- |
| ![Weather layout A](images/screens/weather-a.png) | ![Weather layout B](images/screens/weather-b.png) | ![Weather layout C](images/screens/weather-c.png) |
| Icon, a big temperature, the condition, high, low and chance of rain. | The place name and a big temperature. | Now, in 3 hours and in 6 hours. |

The icons are sun, part cloud, cloud and rain. Snow, sleet, thunderstorms and hail show as rain for now.

## Headlines

Headlines come from Google News, in one of 12 language and region editions, for up to five topics you type in the portal. A new headline shows when no plane is on.

| Layout A | Layout B |
| --- | --- |
| ![Headlines layout A](images/screens/news-a.png) | ![Headlines layout B](images/screens/news-b.png) |
| One headline scrolls across (the picture is one moment of the scroll). | The headline in pages of four lines, 4 seconds each. |

The panel's fonts have plain letters only. An accent or curly quote shows as an odd character pair in layout A and is left out in layout B.

## Clock and the quiet screen

When there is nothing to show, the display draws the clock and date, or a black screen. Pick one under "Layouts". "Swap weather and clock" (under "Panel protection") alternates weather and clock every so many minutes, and so spares the panel one fixed picture.

| Clock and date | Black screen |
| --- | --- |
| ![The clock and date](images/screens/idle-clock.png) | A dark panel. |

The preview page (`preview/index.html`) also draws a radar sweep and three pulsing dots as ideas for the quiet screen. They are drafts, not in the firmware.

## Christmas mode

Switch on **Christmas** under "What to show" and thirteen animated scenes play, one after the other, where weather, headlines and the clock would be. It is **off by default**. The text on the scenes is in the display's [language](operations.md#language); the pictures here show the Portuguese. A plane still comes first and holds the panel for its turn; the scenes then start again from the scene that was due.

The scenes are never dimmed after stillness and never drift (they move all the time anyway), so they keep full colour, at the brightness you set. Night blanking still applies, so a panel set to be dark from 23:30 to 07:30 is dark then. Click a picture to see it move.

The scenes run in this order, round and round, about 3 minutes 30 seconds for the thirteen. A plane in between does not restart the round.

### 1. Snow village (20 s)

![Snow village](images/christmas/village.gif)

Four little houses with lit windows and snow on the roofs, a pine, falling snow, twinkling stars and a moon.

### 2. Santa's sleigh (15 s)

![Santa's sleigh](images/christmas/sleigh.gif)

Santa's sleigh and two reindeer fly across the sky with a sparkling trail, above a tiny town. Then `HO HO HO!` flashes in red and white with gold sparkles.

### 3. The tree (18 s)

![The tree](images/christmas/tree.gif)

A decorated pine with a twinkling star on top. Its lights change style every 6 seconds (slow glow, chasing, rainbow), and four presents drop in one after another at the foot.

### 4. The snowman (12 s)

![The snowman](images/christmas/snowman.gif)

A snowman with a top hat, a scarf and stick arms, in falling snow.

### 5. The fireplace (16 s)

![The fireplace](images/christmas/fireplace.gif)

A brick hearth with a flickering fire, logs, a garland along the mantel and four stockings that sway. The fire is a small simulation: red at the edges, orange in the middle and yellow at the tips, with a few sparks. Its colours are chosen for real LEDs, which turn near-white into pink.

### 6. Santa on the roof (18 s)

![Santa on the roof](images/christmas/roof.gif)

A snow-covered house under the moon. Santa walks up the roof, climbs down the chimney with his sack, the window lights up with a tree inside, and he climbs out, waves and walks away.

### 7. Greetings and the countdown (14 s)

![Greetings](images/christmas/greetings.gif)

`FELIZ NATAL`, `BOAS FESTAS`, `PAZ E AMOR` and `HO HO HO!` in turn, every 3.5 seconds, in changing rainbow colours inside a ring of running lights (in English `MERRY XMAS`, `WARM WISHES`, `PEACE & LOVE`; in French `JOYEUX NOËL`, `BONNES FÊTES`, `PAIX ET AMOUR`). From 31 days before Christmas a gold strip at the bottom counts down: `FALTAM 23 DIAS`, and `FALTA 1 DIA` the day before (`23 DAYS TO GO`, `DANS 23 JOURS`). From 25 December the strip is left out, and it is also left out when the display's clock is not set.

### 8. Weather scene (15 s)

![Weather scene, the examples](images/christmas/weather.gif)

A winter night scene that follows the real weather and says the temperature, with `BRRR` in front when it is 9 °C or colder. With no weather data it steps through three examples, as the picture does. The four looks:

| Rain | Clear | Partly cloudy | Cloudy |
| --- | --- | --- | --- |
| ![Rain](images/christmas/weather-rain.png) | ![Clear](images/christmas/weather-clear.png) | ![Partly cloudy](images/christmas/weather-partly-cloudy.png) | ![Cloudy](images/christmas/weather-cloudy.png) |
| Heavy cloud and a thick fall of snow. | Stars and a moon. | Stars, a moon and a breeze with light snow. | Cloud and light snow. |

The weather comes from the same service as the normal weather screen, so a display that has no location set shows the examples.

### 9. The present (13 s)

![The present](images/christmas/present.gif)

A gift drops in, shakes, opens, and a small toy pops out and bounces. It is a different toy on each round.

### 10. The nativity, Presépio (20 s)

![The nativity](images/christmas/nativity.gif)

The stable at Bethlehem under the Star of Bethlehem, which twinkles with long rays. Mary kneels in blue, Joseph stands with his staff, and the ox and the donkey stand by, nodding now and then. The Child in the manger glows, rings of light spread out from him and sparks rise from the hay. A shooting star crosses the sky, and for a few seconds `GLORIA A DEUS` fades in over the roof in gold.

### 11. The three kings, Reis Magos (18 s)

![The three kings](images/christmas/kings.gif)

A caravan of three kings in red, blue and green, with gold crowns and a gift each, crosses a desert night on camels, following the Star of Bethlehem and its faint beam. The dunes drift slowly and the gifts glint in turn. `REIS MAGOS` fades in while they pass.

### 12. The Advent wreath, Coroa do Advento (16 s)

![The Advent wreath](images/christmas/advent.gif)

A wreath of evergreen with red berries and a bow, and four candles: three purple and one pink (the rose candle of the third week). They are lit one after another, and the word `ADVENTO` turns from lilac to gold as the light grows. When all four burn they are put out with a wisp of smoke and the wreath starts again. The scene always plays the same cycle; it does not follow the real week of Advent.

### 13. Midnight Mass, Missa do Galo (16 s)

![Midnight Mass](images/christmas/mass.gif)

A snowy village church at night, with a stained-glass rose window, a glowing door and a bell tower. The bell swings and its sound spreads in rings, the rooster weathervane on the spire turns with the wind, and villagers in coloured coats walk to the door one by one and go in. `MISSA DO GALO` fades in at the left, in gold.

### Switch it on, and off

1. Open the portal (`http://ledmatrix.local`).
2. Under "What to show", switch on **Christmas** and press **Save**.
3. Weather, headlines and the idle screen grey out. Their settings are kept.

Switch it off again the same way. Nothing else changed in your settings: weather, headlines and layouts return as you left them.

*Label: the scene code is covered by `tools/test_xmas.cpp` (every scene draws, is repeatable, the schedule and the day count). The fireplace was tuned looking at the real panel through a camera (2 December 2026). The option, with the exclusive rules and the greyed-out portal controls, was installed on the author's display on 12 December 2026, and the settings and the portal were checked there. The author is still watching the scenes on the panel.*

## Setup, status and update screens

These screens appear by themselves. You never pick them.

| Screen | Picture | When |
| --- | --- | --- |
| Boot | ![Boot](images/screens/status-boot.png) | At power-up, and while joining Wi-Fi. |
| Setup | ![Setup](images/screens/setup-b.png) | When no Wi-Fi network is saved: the setup network name and password, and `192.168.4.1`. |
| Connected | ![Connected](images/screens/status-connected.png) | For 5 seconds after joining Wi-Fi: the address to open. |
| No Wi-Fi | ![No Wi-Fi](images/screens/status-nowifi.png) | When the board has no Wi-Fi: it keeps trying by itself. |
| Problem | ![Problem](images/screens/status-problem.png) | After data has failed for an hour: 5 seconds at the start of every minute, never over a plane or headline. |
| Update code | ![Update code](images/screens/update-code.png) | While you authorise a firmware update: a 6-digit code to type in the portal. |
| Update code, last 30 seconds | ![Update code, last 30 seconds](images/screens/update-code-last30s.png) | The countdown bar turns red. |
| Update progress | ![Update progress](images/screens/update-downloading.png) | While an update downloads and installs. |
| Update from a file | ![Update from a file](images/screens/update-upload.png) | An uploaded `.bin` file, whose version is not known. |

The setup picture is the form the firmware draws, with the password large (the preview page calls it "B · Static, big password (in use)"). The preview page also draws an earlier draft, "A · All on one screen", which is not in the firmware. A long display name is drawn small or cut at the panel's edge: see the "Setup" and "Status" sections of `preview/index.html`.

A small orange dot flashing in the top-right corner of a live picture means live data is old. See [operations.md](operations.md).

## What panel protection does to a picture

An LED panel that shows one picture for hours can wear the same LEDs. Four settings (under "Panel protection") spare it:

| Setting | Default | Effect |
| --- | --- | --- |
| Pixel drift | On | Static pictures move by one pixel every 3 minutes. |
| Dim when nothing new | On, to 10 percent after 2 minutes | The clock, weather and quiet screens dim, never above your brightness. |
| Night blanking | On, 00:00 to 06:00 | The panel is dark between those local times. |
| Swap weather and clock | Off | Alternates the two when nothing else is on. |

Which pictures are touched:

| Picture | Dims after stillness | Drifts | Night blanking |
| --- | --- | --- | --- |
| Plane | never | yes | yes |
| Headline | never | no (it scrolls or pages) | yes |
| **Christmas scene** | **never** | **no** | yes |
| Weather, clock, quiet screen | yes | yes | yes |
| Boot, setup, connected, no Wi-Fi, update | never | no | never |

Details and the exact wording of each setting are in [operations.md](operations.md), "Panel protection".

## The whole feature list

| Feature | Where to read more |
| --- | --- |
| New planes shown once, with airline, route, aircraft, height and speed; three layouts | [Planes](#planes) |
| Weather from IPMA (Portugal) and Open-Meteo; three layouts | [Weather](#weather) |
| Headlines from Google News, 12 editions, up to five topics; two layouts | [Headlines](#headlines) |
| Clock and date, a black screen, and swapping weather and clock | [Clock and the quiet screen](#clock-and-the-quiet-screen) |
| Christmas mode: thirteen animated scenes (four of them Catholic), a countdown, and the weather scene | [Christmas mode](#christmas-mode) |
| Panel protection: pixel drift, dimming, night blanking | [Protection](#what-panel-protection-does-to-a-picture) |
| Settings page on your home network (`<name>.local`), a name for each display | [operations.md](operations.md) |
| Signed, code-protected firmware updates, rollback and a forced `.bin` upload | [operations.md](operations.md), [security.md](security.md) |
| Identity for each display, and signed requests to your own service | [architecture.md](architecture.md), [security.md](security.md) |
| Example screens with no service at all | [Which screen is on the panel now](#which-screen-is-on-the-panel-now) |
| A preview of the screens in your browser, before you buy anything | `preview/index.html` |

## Make the pictures again

The pictures are made by a script, so they can be redrawn when a screen changes:

```
python3 tools/make_screen_images.py
```

Run it from the repository root. It needs Python 3 with Pillow and numpy, a C++17 compiler and Google Chrome, and writes `docs/images/christmas/` and `docs/images/screens/`. `--only christmas` or `--only preview` redraws one half, and `--chrome` names the Chrome program if it is not in the usual place on macOS. Do not add photographs of a real display to the repository: the script draws everything from the code.
