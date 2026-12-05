
# ESP32 CYD Advent Calendar & Digital Clock

A festive desktop Advent calendar and NTP-synchronized 12-hour digital clock built for the **2.8" ESP32 Cheap Yellow Display (`ESP32-2432S028`)**—compatible with both the original single-USB (ILI9341) and newer dual-USB (ST7789 / color-inverted) board revisions.

## Features
* **Automatic Daily Surprise:** Syncs the current date via NTP over Wi-Fi and automatically displays a new holiday picture (`01.jpg` through `25.jpg`) from the microSD card each day of December.
* **Catch-Up & History Browsing:** Any day from December 1 up to the current date is unlocked. Tap `< Prev` or `Next >` (or tap the left/right side of the image) to browse past days, or tap the top clock bar to jump back to today.
* **12-Hour Clock & Countdown:** Displays live 12-hour time, current date, active picture day, and days remaining until Christmas.
* **One-Touch Display Inversion Fix:** Supports both standard and color-inverted CYD panels without recompiling—hold the top clock bar for 1.5 seconds (or press the physical `BOOT` button) to toggle color inversion. Your setting is saved permanently in NVS flash.

## Hardware Required
* **ESP32-2432S028 (2.8" CYD)** — 320×240 TFT with XPT2046 resistive touch (1-USB or 2-USB variant)
* **MicroSD Card** — Formatted as **FAT32** (32 GB or smaller recommended)

## Quick Start (PlatformIO)

### 1. Prepare the MicroSD Card
1. Copy the 25 JPEG files (`01.jpg` through `25.jpg`) from the `sd_card/` folder directly into the **root directory** of a FAT32-formatted microSD card.
2. Insert the card into the CYD's microSD slot.
*(Optional: To build your own custom 25-image pack, place 25 landscape images in `raw_images/`, update `manifest.txt`, and run `python prep_advent_images.py`.)*

### 2. Configure Wi-Fi & Timezone
Open `src/main.cpp` and update your Wi-Fi credentials and POSIX timezone string:
```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* TZ_INFO   = "EST5EDT,M3.2.0,M11.1.0"; // Default: US Eastern Time
```

#### Common POSIX Timezone Strings
Replace `TZ_INFO` with the string matching your region (automatically handles Daylight Saving Time):

| Region / Timezone | POSIX `TZ_INFO` String |
| :--- | :--- |
| **US Eastern** (New York, Ohio, Florida) | `EST5EDT,M3.2.0,M11.1.0` |
| **US Central** (Chicago, Texas) | `CST6CDT,M3.2.0,M11.1.0` |
| **US Mountain** (Denver, Colorado) | `MST7MDT,M3.2.0,M11.1.0` |
| **US Mountain – No DST** (Arizona) | `MST7` |
| **US Pacific** (Los Angeles, Seattle) | `PST8PDT,M3.2.0,M11.1.0` |
| **US Alaska** | `AKST9AKDT,M3.2.0,M11.1.0` |
| **US Hawaii** | `HST10` |
| **UK / Ireland** (London, Dublin) | `GMT0BST,M3.5.0/1,M10.5.0` |
| **Central Europe** (Berlin, Paris, Rome) | `CET-1CEST,M3.5.0,M10.5.0/3` |
| **Australia Eastern** (Sydney, Melbourne) | `AEST-10AEDT,M10.1.0,M4.1.0/3` |
| **Japan** (Tokyo – No DST) | `JST-9` |
| **UTC** | `UTC0` |

*Don't see your city? Find your exact POSIX string in the [nayarsystems/posix_tz_db zones.csv list](https://github.com/nayarsystems/posix_tz_db).*

### 3. Build & Flash
Open the project folder in **VS Code + PlatformIO** and click **Upload** (or run `pio run -t upload`). All `TFT_eSPI`, `TJpg_Decoder`, and `XPT2046_Touchscreen` settings are pre-configured in `platformio.ini`.

## Controls
* **Browse Past Days:** Tap the `< Prev` or `Next >` pill buttons (or tap the left/right half of the picture).
* **Return to Today:** Tap anywhere on the top clock header bar.
* **Fix Inverted Colors:** Press and hold the top clock header bar for **1.5 seconds**, or press the physical **`BOOT` (`GPIO 0`)** button on the back of the board.

## Project Structure
* `platformio.ini` — PlatformIO configuration and self-contained `TFT_eSPI` pin/driver flags
* `src/main.cpp` — Main ESP32 firmware (NTP clock, SD JPEG rendering, touch UI, NVS settings)
* `sd_card/` — Pre-formatted `320×192` baseline JPEGs (`01.jpg` – `25.jpg`) ready for the microSD root
* `prep_advent_images.py` — Optional Python batch-resize and manifest generator script
* `IMAGES.md` — Source URLs and Public Domain / CC0 status for every image

## License
* **Firmware & Scripts (`src/`, `platformio.ini`, `prep_advent_images.py`):** Licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see the [LICENSE](LICENSE) file for details.
* **Images (`sd_card/01.jpg` – `25.jpg`):** Sourced from Wikimedia Commons under **U.S. Public Domain / CC0 1.0** status with no copyright restrictions. See [IMAGES.md](IMAGES.md) for individual source links and public domain details.