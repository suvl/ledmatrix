# User manual: living with your display

This page is for the person who lives with a working LedMatrix display. It says what the panel shows, what the buttons do, what every setting does, how to do the everyday things, and how to put the display on another Wi-Fi network. You do not need to have built the display yourself, and you need no Terminal for anything here except one optional command that is marked.

It does not cover building a display ([install.md](install.md)), running the data service ([hosting.md](hosting.md)) or the long form of every error message ([operations.md](operations.md)). It links to them where they go deeper.

*Label: written on 24 December 2026 for firmware 1.3.0, from the code (`ledmatrix.ino`, `net.cpp`, `setuppage.h`, `settings.cpp`, `protect.cpp`, `live.cpp`, the portal page) and from the other guides. Nothing was run on a display for this page. Where a step was verified on the author's own display, the guide it comes from says so: the Wi-Fi reset in [install.md](install.md) (step 4), updates and the portal in [operations.md](operations.md). The diagram was drawn with Mermaid 11.17.2 in Chromium, in the light and the dark theme, to check that it reads. The pictures are drawn by `tools/make_screen_images.py` with made-up example data; none is a photograph.*

A display is called `ledmatrix` until somebody renames it, so this page writes its address as `http://ledmatrix.local`. If yours has another name, use `http://<name>.local` wherever you read that address. The words on the panel are shown here in English; a display set to Portuguese or French shows its own words in the same places.

**Contents**

- [The display in one minute](#the-display-in-one-minute)
- [The buttons](#the-buttons)
- [Reset the Wi-Fi](#reset-the-wi-fi)
- [What the panel shows](#what-the-panel-shows)
- [The settings page (the portal)](#the-settings-page-the-portal)
- [Every setting, section by section](#every-setting-section-by-section)
- [How to...](#how-to)
- [Update the firmware](#update-the-firmware)
- [When something looks wrong](#when-something-looks-wrong)
- [What is kept, and what is lost](#what-is-kept-and-what-is-lost)
- [Where to read more](#where-to-read-more)

## The display in one minute

- **Planes come first.** When a plane comes within your radius, the panel shows its card once: airline, route, aircraft type, height and speed.
- **Between planes** it shows a new headline when one arrives, then rests on the weather, or on a clock. In the optional Christmas mode, thirteen animated scenes take the place of weather, headlines and the clock.
- **You set it up on a web page that the display serves itself**, called the [portal](glossary.md#portal): `http://ledmatrix.local`, from any phone or computer on the same home network. There is no app, no account and no password.
- **The board has two buttons you use**, UP and DOWN, and a RESET button.
- **It looks after itself.** It dims when nothing happens, goes dark at night, moves a still picture by a pixel now and then, and looks for new firmware once a day. It never installs anything unless you type a code that appears only on the panel.

| I want to... | Go to |
| --- | --- |
| Put the display on a new router or a new Wi-Fi password | [Reset the Wi-Fi](#reset-the-wi-fi) |
| Wake a dark or dim panel | [The buttons](#the-buttons) |
| Understand a picture, a dot or a message on the panel | [What the panel shows](#what-the-panel-shows) |
| Open the settings page | [The settings page](#the-settings-page-the-portal) |
| Know what one setting does | [Every setting](#every-setting-section-by-section) |
| Change the night hours, the planes I see, the headlines, the language | [How to...](#how-to) |
| Install a new firmware version | [Update the firmware](#update-the-firmware) |
| Fix something | [When something looks wrong](#when-something-looks-wrong) |

## The buttons

The buttons are on the board behind the panel. Adafruit's guide describes three along one edge of the board, RESET at the top, UP in the middle and DOWN at the bottom, and a separate small button marked BOOT. Read the printed labels on your own board, and do not confuse UP with BOOT.

| Button | How | What happens |
| --- | --- | --- |
| **UP** or **DOWN** | A short press | **Wakes the panel.** A dimmed panel goes back to your brightness. A panel that is dark for the night lights up for 30 seconds. |
| **UP** or **DOWN** | A short press, while the panel shows example screens | The same, and it steps to the next (UP) or the previous (DOWN) example screen. |
| **UP** | Hold for 5 seconds | **Forgets the Wi-Fi network** and restarts the display in setup mode. A thin amber line grows along the bottom edge of the panel while you hold. Let go before it reaches the right edge and nothing happens. See [Reset the Wi-Fi](#reset-the-wi-fi). |
| **RESET** | Press once | Restarts the display, like unplugging it and plugging it in again. Your settings stay. The list of recent planes and the problem list start empty. |
| **BOOT** | | Only for putting firmware on the board over USB ([install.md](install.md)). Leave it alone. |

Two things to know:

- Holding UP works whatever the panel shows, including `NO WIFI`. That is what it is for.
- Do not hold UP while a firmware update is being installed. The display restarts when the 5 seconds are up, update or not.

## Reset the Wi-Fi

"Reset the Wi-Fi" means: make the display forget the Wi-Fi network it knows, and tell it another one. You do it when you have a new router, a new network name or a new Wi-Fi password, when you move the display to another home, or when the panel says `NO WIFI` and the old network is gone for good.

**Only the network name and its password are forgotten.** Every setting, the display's name, its language and its identity for the data service stay as they are.

> [!NOTE]
> A `NO WIFI` screen does not always need a reset. If your router was only switched off or restarted, leave the display alone: it keeps trying and joins again by itself.

### The whole procedure in one picture

```mermaid
flowchart TD
    subgraph s1["1. Start setup mode, either way"]
        hold["At the display:<br/>hold UP for 5 seconds"]
        forget["In the portal:<br/>Forget this Wi-Fi network"]
        hold -. or .- forget
    end
    s1 --> setup["2. The panel shows<br/>a network name,<br/>WIFI PASSWORD,<br/>8 characters<br/>and 192.168.4.1"]
    setup --> join["3. Phone or computer:<br/>join that network<br/>with that password"]
    join --> open["4. Open http://192.168.4.1<br/>(it may open by itself)"]
    open --> form["5. Pick your home network,<br/>type its password,<br/>press Save and connect"]
    form --> result{"6. The display restarts.<br/>What does the panel show?"}
    result -->|"WIFI OK"| done(["7. Done. Go back to your<br/>usual Wi-Fi and open<br/>http://ledmatrix.local"])
    result -->|"NO WIFI"| again["Wrong name or password,<br/>out of range,<br/>or a 5 GHz network"]
    again -.->|"hold UP for 5 seconds"| s1
```

### Step by step

You need to stand where you can read the panel, with a phone or a computer in your hand. The whole thing takes about two minutes.

1. **Start setup mode.** There are two ways, and both end in the same place.
   - **At the display (always works):** hold the **UP** button for 5 seconds. A thin amber line grows along the bottom edge of the panel. When it reaches the right edge, the display restarts.
   - **From the portal (only while the display is still on a network you can reach):** open `http://ledmatrix.local`, scroll to **Wi-Fi and device**, press **Forget this Wi-Fi network** and confirm the question "Forget this Wi-Fi network and restart into setup mode?". The page says "Forgotten" and the display restarts.
2. **Read the panel.** For a few seconds it shows `ledmatrix` and `connecting...` while the board looks for the networks around it. Then it shows the setup screen: a network name in amber (the display's own name, `ledmatrix` unless it was renamed), the words `WIFI PASSWORD`, a password of 8 characters, and `192.168.4.1`. The display has started a small Wi-Fi network of its own. The password is made up fresh every time; it uses capital letters and digits, and never the look-alikes 0, O, 1 and I.
3. **Join that network** from your phone or computer: open its Wi-Fi list, choose the name on the panel, and type the password from the panel. Your device may warn that this network has no internet. That is true. Stay connected.
4. **Open the setup page.** It may open by itself, like the sign-in page of a hotel Wi-Fi. If it does not, open `http://192.168.4.1` in a browser. Type `http`, not `https`.
5. **Fill in the form.**
   - Three links at the top switch the page between English, Português and Français. The language of the page becomes the language of the display.
   - Under **Network**, pick your home network. The list holds up to 20 networks that the board found, strongest first.
   - If yours is not in the list, or it is a hidden network, choose **Other network...** at the end of the list. A box appears: type the exact name in it.
   - Type the Wi-Fi password under **Password**. Capital and small letters matter.
   - Press **Save and connect**.
6. **Watch the panel.** The page says "Saved". About 2.5 seconds later the display restarts and shows `ledmatrix` and `connecting...`. When it has joined, it shows `WIFI OK`, its address and `ledmatrix.local` for 5 seconds, and then its normal pictures.
7. **Put your phone or computer back on your usual Wi-Fi** and open `http://ledmatrix.local`. Your settings are as you left them.

### What the panel shows along the way

| Setup screen (step 2) | Joining (step 6) | Joined (step 6) | Could not join |
| --- | --- | --- | --- |
| ![The setup screen: the network name ledmatrix, WIFI PASSWORD, an example password and 192.168.4.1](images/screens/setup-b.png) | ![The boot screen: ledmatrix, connecting](images/screens/status-boot.png) | ![The connected screen: WIFI OK, an address and ledmatrix.local](images/screens/status-connected.png) | ![The no Wi-Fi screen: a red cross, NO WIFI, hold UP 5s, to set up](images/screens/status-nowifi.png) |
| Stays until you finish the form. The password in the picture is an example. | Up to about 20 seconds. | 5 seconds. The address is the one to use if the name does not open. | Start again at step 1. |

### If it does not work

| What you see | Why | What to do |
| --- | --- | --- |
| No network with the display's name in your Wi-Fi list | The panel is not on the setup screen yet, or you are too far away. | Check that the panel shows the setup screen. Wait a few seconds if it still says `connecting...`. Move closer. |
| You joined the display's network, and no page opens | Your device did not open the sign-in page by itself, or a VPN or private DNS is in the way. | Type `http://192.168.4.1` yourself. Switch off a VPN or private DNS on that device for a moment. Keep the connection when the device says there is no internet. |
| Your home network is not in the list | It is hidden, it was out of reach when the board looked, or it is a 5 GHz network. The board looks once, when setup mode starts. | Choose **Other network...** and type the name. Or press **RESET** once: the board looks again (and shows a new password). |
| The page says "Enter a network name (up to 32 characters) and a password (up to 63)." | The name was empty or too long, or the password too long. | Correct it and press **Save and connect** again. |
| The panel says `NO WIFI` after you saved | The name or the password was wrong, the network is out of range, or it is 5 GHz only. | Hold **UP** for 5 seconds and do it again. Read the new password on the panel: the old one no longer works. |
| `http://ledmatrix.local` does not open afterwards | Your phone is still on the display's network, or on a guest network, or the name is not found. | Go back to your usual Wi-Fi. Use the address that the `WIFI OK` screen showed (press **RESET** once to see it again). See [Open the settings page](#open-it). |

### Good to know

- **The display can use 2.4 GHz Wi-Fi only.** If your router has separate 2.4 GHz and 5 GHz networks, pick the 2.4 GHz one.
- **Setup mode waits for you.** It has no time limit, and there is no cancel: to go back to the old network, enter the old network again.
- **The setup network is named after the display.** A display that was renamed `kitchen` starts a network called `kitchen`.
- **The display's address may be different on the new network.** The name (`ledmatrix.local`) stays the same.
- **Your settings are not erased.** That is handy for you, and worth remembering before you pass the display on to somebody else: your location, your headline topics and the address of your data service are still on the board. Change them in the portal first.
- **The portal has no password**, so anybody on your home network can press **Forget this Wi-Fi network**. If the panel shows the setup screen and nobody at home did it on purpose, that is the likely reason. Nothing is lost: do the steps above.

The same steps, with what was verified on the author's display, are in [install.md](install.md), "Wi-Fi setup (setup mode)".

## What the panel shows

The panel shows one picture at a time. It takes the first line of this list that applies:

1. **A status screen**, when the display is starting, in setup mode, without Wi-Fi, or installing an update (the table further down).
2. **Example screens**, when no data service address is saved: made-up flights, weather and headlines, so that you can see the display work.
3. **A plane** that has just come into your radius. It stays for the number of seconds you set (10 by default) and is never cut short. The same plane is not shown again for 30 minutes.
4. **A new headline**, once, for as long as it takes to read (35 seconds at most).
5. **The Christmas scenes**, if Christmas mode is on. Headlines are then not shown.
6. **The weather**, if it is switched on and the data has arrived.
7. **The clock and date**, or a black screen.

| A plane | A headline | The weather | The clock |
| --- | --- | --- | --- |
| ![A flight card with a placeholder logo, the route, the aircraft and its height and speed](images/screens/flight-a.png) | ![A headline scrolling across the panel](images/screens/news-a.png) | ![The weather: an icon, a big temperature, high, low and the chance of rain](images/screens/weather-a.png) | ![The clock and date](images/screens/idle-clock.png) |

Each of these has two or three layouts to choose from, and the thirteen Christmas scenes are animated. [screens.md](screens.md) shows them all.

**Why do I never see the clock?** With the default settings the display rests on the weather, so the clock appears only when there is no weather to show. Switch on **Swap weather and clock** (under "Panel protection") to see both in turn, or switch **Weather** off.

### Signals on top of a picture

| What you see | What it means | What to do |
| --- | --- | --- |
| A dark panel | Night blanking: by default the panel is dark from 00:00 to 06:00. | Nothing. A short press of UP or DOWN lights it for 30 seconds. |
| A dim picture | No new plane for a while (2 minutes by default), so the weather or the clock is dimmed. The next plane is shown at your brightness. | Nothing. A short press of UP or DOWN brings the brightness back. |
| A picture that sits one pixel to the right or lower than before | Pixel drift: a still picture moves by one pixel every 3 minutes. | Nothing. |
| A small orange square that blinks in the top right corner | The [data is stale](glossary.md#stale-data-dot): no fresh flights for 5 minutes, or no fresh weather for 2 hours. | It stops by itself when data arrives. If it stays, open the portal and read "Problems". |
| `PROBLEM`, `Data is failing`, `See the portal:` and the display's address, for 5 seconds at the start of every minute | One kind of data has been failing for an hour and still is. | Open the portal and read "Problems". |
| A thin amber line that grows along the bottom edge | The UP button is being held. | Let go, unless you want to reset the Wi-Fi. |

### Status screens

These appear by themselves. They are never dimmed and never dark at night, so you can always read them.

| Screen | What it shows | When |
| --- | --- | --- |
| Boot | `ledmatrix`, `connecting...` | When the display starts, and while it joins Wi-Fi. |
| Setup | A network name, `WIFI PASSWORD`, 8 characters, `192.168.4.1` | No Wi-Fi network is saved. See [Reset the Wi-Fi](#reset-the-wi-fi). |
| Connected | `WIFI OK`, the display's address, `ledmatrix.local` | For 5 seconds after it joins Wi-Fi. |
| No Wi-Fi | A red cross, `NO WIFI`, `hold UP 5s`, `to set up` | The display could not join within about 20 seconds, or lost the connection. It keeps trying. |
| Update code | `UPDATE`, a countdown, six digits, `Type it in portal` | You pressed **Update** in the portal. See [Update the firmware](#update-the-firmware). |
| Update progress | `UPDATE`, a percentage, a version and a word such as `Downloading` | While an update comes in. The panel then goes dark for about 13 seconds on purpose, and lights up again with `Restarting`. |

## The settings page (the portal)

### Open it

1. Put your phone or computer on the **same home network** as the display. A guest network does not work, and neither does a VPN that sends everything elsewhere.
2. Open **`http://ledmatrix.local`** in a browser. Type `http`, not `https`. Your browser may call the page "Not secure": the page lives on your home network only.

If the name does not open, use the display's IP address instead, for example `http://192.0.2.10` (yours is different). You find it:

- on the panel, on the `WIFI OK` screen, for 5 seconds after the display starts (press **RESET** once to see it again);
- in your router's list of connected devices, under the display's name.

If the page says "This display answers only to its own name (for example ledmatrix.local) or its own IP address. Open it that way.", you reached the display by some other name, such as one your router made up (`ledmatrix.lan`). Use `ledmatrix.local` or the IP address.

### How saving works

- **Nothing changes until you press Save**, the amber button in the bar at the bottom. The bar then says "Saved." in green.
- **Brightness is the exception.** It applies, and is saved, as soon as you let go of the slider.
- The buttons under "Firmware", "Install a .bin file" and **Forget this Wi-Fi network** act at once. They need no Save.
- **If one value is not allowed, nothing is saved**, not even the values that were fine. The bar turns orange and says which value and why, for example "The radius must be between 1 and 250 km."
- A saved setting takes effect at once, without a restart. The one exception is the **Display name**, which restarts the display (about 20 seconds).
- Settings live on the board. They survive a power cut, a restart and a firmware update.

> [!NOTE]
> The portal has no password. Anybody on your home network can open it and change settings. The one thing that needs more is installing firmware: that needs a code that appears only on the panel. [security.md](security.md) explains what this means.

## Every setting, section by section

The sections are in the order of the page.

### Language

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **Language** | The language of the portal, of the Wi-Fi setup page and of the words on the panel. It changes when you press Save, without a restart. | English, Português (European Portuguese), Français | English, or the language the setup page was in when the Wi-Fi was set |

Not translated: the headlines (see "Headline topics"), the names of airlines, airports and places, and the names UP and DOWN printed on the board.

### What to show

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **Nearby flights** | Shows planes that come within your radius. Needs a location (see "Location"). | On, off | On |
| **Weather** | Shows the weather for your location when nothing more urgent is on. Works anywhere in the world. | On, off | On |
| **Headlines** | Shows each new headline once. Needs at least one topic (see "Headline topics"). | On, off | On |
| **Christmas** | Plays thirteen animated Christmas scenes, one after the other, in the place of weather, headlines and the clock. Planes still come first. | On, off | Off |
| **Show each new plane for ... seconds** | How long a plane's card stays on the panel. It is also how long each example screen stays. | 3 to 60 seconds | 10 |
| **Cycle every plane in range** | Off: each plane is shown once, when it arrives. On: every plane in range is shown in turn, nearest first, for as long as it stays in range. Weather, the clock and headlines then appear only when no plane is in range. | On, off | Off |

While **Christmas** is on, the switches for weather and headlines, the headline topics and their language, the swap of weather and clock, and the layouts for weather, headlines and the idle screen are greyed out. Their values are kept and come back when you switch Christmas off.

If you switch all of flights, weather, headlines and Christmas off, the display shows the clock (or the black screen).

### Display

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **Brightness** | Full brightness of the panel. Applies when you let go of the slider. If bright pictures sparkle, lower it: the power supply may be weak ([install.md](install.md), step 1). | 10 to 100 percent, in steps of 5 | 100 |

### Panel protection

LEDs that show the same picture for hours can wear unevenly. This is called [burn-in](glossary.md#burn-in). These settings spare the panel.

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **Pixel drift** | Moves a still picture (a plane card, the weather, the clock) by one pixel every 3 minutes, round four positions. Headlines and Christmas scenes move anyway and do not drift. | On, off | On |
| **Dim when nothing new** | Dims the weather and the clock after a time with no new plane. Planes, headlines and Christmas scenes are never dimmed. A new plane or a short press of UP or DOWN brings the brightness back. | On, off | On |
| **After (minutes)** | How long without a new plane before it dims. | 1 to 120 | 2 |
| **Dim level (%)** | How bright the dimmed picture is, as a percent of full brightness. It is never above your Brightness setting. | 5 to 100 | 10 |
| **Night blanking** | Makes the panel dark between two times of day. Planes and headlines do not wake it. A short press of UP or DOWN lights it for 30 seconds. | On, off | On |
| **Dark from**, **Dark until** | The two times, in the display's own time zone (see "Time zone"). A start later than the end runs past midnight, for example 23:00 to 07:00. Two equal times mean no blanking. | A time of day each | 00:00 and 06:00 |
| **Swap weather and clock** | Shows the weather and the clock in turn when nothing else is on, so that neither stays for hours. Not used in Christmas mode. | On, off | Off |
| **Every (minutes)** | How often the two swap. | 1 to 240 | 15 |

Under these settings the line "Panel now:" says what the panel is doing at this moment, for example `dimmed to 10 %` or `dark (night blanking)`.

Nothing is dark at night until the display has set its clock from the internet. If the panel is dark at the wrong hours, the time zone is almost always the reason.

### Layouts

Each kind of picture has a few designs. Click a picture in the portal to choose one; they are drawn there at the panel's real size, with example data. [screens.md](screens.md) shows them all.

| Setting | Choices | Default |
| --- | --- | --- |
| **Flight card** | A: logo, three lines of text, the aircraft, and a strip with height and speed. B: logo, three lines and the name of the destination. C: no logo, the whole panel is figures. | A |
| **Weather** | A: an icon, a big temperature, the condition, high, low and chance of rain. B: the place name and a big temperature (outside Portugal it says `WEATHER`). C: now, in 3 hours and in 6 hours. | A |
| **Headlines** | A: one headline scrolls across. B: the headline in pages of four lines, 4 seconds each. | A |
| **When there is nothing to show** | Clock and date, or Black screen. | Clock and date |
| **24-hour clock** | On: 21:47. Off: a 12-hour clock. | On |

The weather has four icons: sun, part cloud, cloud and rain. Snow, sleet, hail and thunderstorms are drawn as rain.

### Location

One point on the map decides three things: which planes count as near, where the weather is for, and which time zone the map suggests.

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **The map, the pin and the search box** | Click the map, drag the pin, or search for a place to set the point. | | No location |
| **Latitude**, **Longitude** | The same point as numbers. Type them if the map does not load. | -90 to 90, -180 to 180 | Empty |
| **Radius (km)** | How far from the point a plane may be and still be shown. | 1 to 250 | 15 |
| **Lowest altitude (ft)**, **Highest altitude (ft)** | Only planes between these two heights are shown. The lowest cannot be above the highest. | 0 to 60000 feet | 0 and 45000 |

- **Without a location there are no flights and no weather.**
- The display sends the point and the radius to your data service with each request. You can pin a point near your home and not the home itself.
- The map, its search and the suggestion of a time zone need the internet **in your browser**, not on the display. If they do not load, type the numbers and choose the time zone by hand.

### Time zone

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **Time zone** | Sets the clock on the panel and the hours of night blanking. Moving the pin on the map picks the zone for that place; type in the box to choose another. | Any zone in the list, such as `Europe/Paris` | `Europe/Lisbon` |

The line under the box says what time it is in that zone and what the display's own clock reads. The two should agree. The display gets the time from the internet, so it needs a working connection for it.

### Recent planes

A list, with nothing to set: the last 60 planes the display counted, newest first, with the time, flight, airline, route, aircraft and height. It is kept in memory and starts empty after a restart. Use it to answer "did it miss that plane?". A plane that is not in the list was outside your radius or your altitude limits, or the service had no data for it.

### Data service

The display gets its flights, weather and headlines from a small program called the [service](glossary.md#service). Whoever installed your display set this section up. You rarely touch it.

| Item | What it is |
| --- | --- |
| **Service address** | The host name of the service, such as `apis.example.com` (a name only: the portal drops `https://` and anything after the name). **If you empty it, the display goes back to example screens.** Change it only when the service moves. |
| **This board's ID** | Twelve characters that name this board. It is not a secret. The service knows the display by it. |
| The sentence under the ID | Whether the board can prove who it is to the service. "The identity record is in place..." is the good one. |
| **Test connections** | Tries three connections and takes up to half a minute. Only the first line matters, the one for your service: `OK` means the service answered and accepted this display. The line for an IPv6-only host is expected to fail on many home networks. |
| The line of text at the bottom | What is happening now: whether the clock is set, how old the flights, weather and headlines are, and the last problem. `Flights 12 s ago (0 in range).` is a healthy line: the display asked 12 seconds ago and no plane is in your radius. |

The display asks for flights every 30 seconds, for weather every 15 minutes and for headlines every 30 minutes.

### Problems

A list, with nothing to set: the last 10 different problems the display ran into, newest first, each as a plain sentence with the time and how often it happened. "No problems since the last restart." in green is the good state. The list is kept in memory and is empty after a restart. [operations.md](operations.md), "Reading the Problems section", explains every sentence.

### Firmware

Shows the version the display runs. **Check now** asks the service whether a newer one exists. When there is one, a box "New firmware available" appears with an **Update** button. See [Update the firmware](#update-the-firmware).

### Install a .bin file

An escape route for the person who looks after the display, for when the normal update cannot work. It installs a firmware file from your computer and skips some of the checks. Do not use it unless you built the file yourself or trust where it came from. [operations.md](operations.md), "The forced `.bin` upload".

### Headline topics

| Setting | What it does | Choices | Default |
| --- | --- | --- | --- |
| **The five topic boxes** | Each is one search in Google News, for example `Benfica` or `NASA`. The display shows new headlines that match. With no topic there are no headlines. | Up to 5 topics, each up to 40 characters | Empty |
| **Headlines language and region** | Which Google News edition is searched. Write your topics in the language of the edition you pick. | Portuguese (Portugal, Brazil), English (United Kingdom, United States, Australia, Canada), Spanish (Spain, Mexico), French (France), German (Germany), Italian (Italy), Dutch (Netherlands) | Portuguese (Portugal) |

The panel's letters are plain ones. An accented letter or a curly quote in a headline shows as an odd pair of characters in layout A and is left out in layout B.

### Wi-Fi and device

| Item | What it does |
| --- | --- |
| **Display name** | What the display is called on your network: the portal is at `<name>.local`, your router lists it under that name, and its setup Wi-Fi network has that name. Use 1 to 24 letters, digits or hyphens, with no hyphen at the start or the end; capital letters become small ones. The default is `ledmatrix`. **Saving a new name restarts the display** (about 20 seconds). Change it only if you have more than one display on the same network. |
| The line "Connected to ..." | The network the display is on, the strength of the signal (in dBm: closer to zero is better), its address and how long it has been running. |
| **Forget this Wi-Fi network** | Makes the display forget its Wi-Fi network and restart in setup mode. It asks first. See [Reset the Wi-Fi](#reset-the-wi-fi). |

## How to...

**Wake the panel at night, or when it is dim.** Press UP or DOWN briefly.

**Change the hours the panel is dark.** Portal, "Panel protection": set **Dark from** and **Dark until**, for example 23:00 and 07:00, and press Save. To keep the panel on all night, switch **Night blanking** off.

**Make the resting picture brighter, or dim it later.** Portal, "Panel protection": raise **Dim level (%)**, or raise **After (minutes)**, or switch **Dim when nothing new** off.

**See more planes.** Portal, "Location": raise the **Radius (km)**, a little at a time. With a wide radius near a busy airport, planes can hold the panel most of the day.

**See only low planes, or only high ones.** Portal, "Location": set **Highest altitude (ft)** to, say, 10000 for planes landing and taking off, or **Lowest altitude (ft)** to 25000 for planes passing high above.

**Keep every plane on the panel while it is in range.** Portal, "What to show": switch on **Cycle every plane in range**.

**Get headlines about what interests you.** Portal, "Headline topics": pick your **Headlines language and region** first, then type up to five topics in that language, and press Save. A headline is shown once, so a quiet topic can go a long time without one.

**See the clock as well as the weather.** Portal, "Panel protection": switch on **Swap weather and clock**.

**Switch Christmas mode on or off.** Portal, "What to show": **Christmas**, then Save. Your weather, headline and clock settings are kept for afterwards.

**Change the language.** Portal, "Language", then Save. The page and the panel change at once.

**Move the display to another room.** Unplug it, move it, plug it in. If it is still in reach of the same Wi-Fi, there is nothing else to do.

**Move the display to another Wi-Fi network, or change the Wi-Fi password.** [Reset the Wi-Fi](#reset-the-wi-fi).

**Restart the display.** Press **RESET** once, or unplug it for 10 seconds. No saved setting is lost.

**Give each of two displays its own name.** Portal, "Wi-Fi and device": type a **Display name** such as `kitchen` and press Save. The display restarts and is then at `http://kitchen.local`. [install.md](install.md), "A second display".

**Remove your location.** Empty the **Latitude** and **Longitude** boxes and press Save. Flights and weather then stop. (Read in the portal's code; not tried on a display.)

**Keep a copy of your settings** (optional, needs a Terminal). The portal has no export button. This command saves the settings to a file. The folder in it is the private one that [install.md](install.md) makes in step 6; any private folder that exists will do. The file holds your location, so keep it private. It holds no password and no key. [operations.md](operations.md), "Backups", has the details and the command that puts them back.

```
curl -s http://ledmatrix.local/api/settings -o ~/ledmatrix-secrets/ledmatrix-settings.json
```

## Update the firmware

The [firmware](glossary.md#firmware) is the program on the board. The display asks the service once a day whether a newer version exists. It only tells you: nothing is installed without you.

1. **Open the portal.** If a newer version exists, an amber banner at the top says so, and the "Firmware" section shows a box "New firmware available" with the version and its notes. If you see neither, press **Check now**.
2. **Read the "From:" line** in the box. It must name your own service.
3. **Press Update.** The panel shows `UPDATE` and a 6-digit code. The code appears only on the panel.
4. **Type the code** in the portal and press **Confirm**. The code works for 3 minutes and for 3 tries.
5. **Wait, and do not unplug the display.** The panel shows the progress, goes dark for about 13 seconds while the new firmware is written (this is on purpose), shows `Restarting`, and starts again.
6. **Leave it alone for 3 more minutes.** The new version is on trial: it must prove that Wi-Fi, the portal, the panel and the service work. If it cannot, the display goes back to the previous version by itself. When the portal says "Version ... is running on this display.", it is done.

Your settings, the Wi-Fi network and the display's name are kept. If the portal shows a red box, nothing was changed; the box says why in plain words. The long version, with every message and what to do about it, is in [operations.md](operations.md), "Firmware updates".

## When something looks wrong

Start at the panel, then open the portal and read "Problems". Most things are found there.

| What you see | What it usually is | What to do |
| --- | --- | --- |
| The panel is dark | Night blanking (00:00 to 06:00 by default). | Press UP once. If it lights for 30 seconds, all is well. If the hours are wrong, check the time zone. If it stays dark, check the power to the panel and to the board. |
| The picture is dim | Dimming after 2 minutes without a plane. | Normal. Change it under "Panel protection" if you want. |
| `NO WIFI` | The Wi-Fi is down, out of reach or changed. | If the router is only restarting, wait. If the network or its password changed, [reset the Wi-Fi](#reset-the-wi-fi). |
| A network name, `WIFI PASSWORD` and 8 characters | Setup mode: the display has no Wi-Fi network saved. | Do the steps of [Reset the Wi-Fi](#reset-the-wi-fi) from step 2. |
| Made-up planes, weather of 18 degrees and sample headlines | Example screens: no service address is saved. | Fill in **Service address** under "Data service" and Save. |
| A blinking orange square | Data is stale. | Read the line under "Data service" and the "Problems" section. Press **Test connections**. |
| `PROBLEM`, `Data is failing` | One kind of data has failed for an hour. | Read "Problems". [operations.md](operations.md) lists every sentence and what to do. |
| No planes for hours | Nothing flew through your radius and altitude limits, or flights are off, or no location is set. | Look at the line under "Data service": `Flights 12 s ago (0 in range)` means it works. Widen the radius under "Location". |
| No headlines | No topic, a quiet topic, or topics in another language than the edition. | Check "Headline topics". A headline is shown only once. |
| Odd characters in a headline | Accented letters: the panel has plain letters only. | Nothing to fix. Layout B leaves them out. |
| The clock is wrong | The time zone. | Portal, "Time zone": pick the right one and Save. |
| Only weather, never the clock | By design: the display rests on the weather. | Switch on **Swap weather and clock**. |
| The picture is upside down | The panel is mounted the other way up. | Turn the panel. There is no setting for it. |
| The portal does not open | Your device is on another network, or the name is not found. | See [Open it](#open-it). Try the IP address. |
| "This display answers only to its own name..." | You opened it by a name that is not its own. | Use `ledmatrix.local` or the IP address. |
| A red box in "Firmware" | An update was refused or rolled back. Nothing is broken: the display runs the version it had. | Read the sentence in the box, then [operations.md](operations.md), "Firmware updates". |

If the display does not start at all, or keeps restarting, it needs a USB cable and the person who built it: [operations.md](operations.md), "The USB recovery".

## What is kept, and what is lost

| | A restart or a power cut | A Wi-Fi reset | A firmware update |
| --- | --- | --- | --- |
| The settings from the portal, with the display name and the language | Kept | Kept | Kept |
| The Wi-Fi network and its password | Kept | **Forgotten** | Kept |
| The display's identity for the data service | Kept | Kept | Kept |
| The list of recent planes and the problem list | Lost: they start empty | Lost | Lost |
| What is on the panel right now | Lost: fresh data arrives within a minute or so | Lost | Lost |

Nothing you do on this page erases the settings. To change them, use the portal.

## Where to read more

| For | Read |
| --- | --- |
| Every screen and layout, with pictures and the Christmas animations | [screens.md](screens.md) |
| Running a display day to day, every problem sentence, updates and rollback in full, backups | [operations.md](operations.md) |
| Building a display, the first Wi-Fi setup, a second display | [install.md](install.md) |
| What protects the display, and what does not | [security.md](security.md) |
| A word you do not know | [glossary.md](glossary.md) |
| Help | [GitHub issues](https://github.com/suvl/ledmatrix/issues). Remove private values first, such as your location and your Wi-Fi name. |
