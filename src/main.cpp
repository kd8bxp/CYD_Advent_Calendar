/* Dec 2026, LeRoy F. Miller and Gemini. v2.0.1

 Copyright (C) 2026 LeRoy F. Miller
 This program is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 GNU General Public License for more details.

*/


#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include <XPT2046_Touchscreen.h>

// --- Wi-Fi & Time Settings ---
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* TZ_INFO   = "EST5EDT,M3.2.0,M11.1.0"; // Default: US Eastern Time

// --- CYD Touch Pins (Dedicated VSPI) ---
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

// --- CYD MicroSD Pins (Dedicated HSPI) ---
#define SD_SCK  18
#define SD_MISO 19
#define SD_MOSI 23
#define SD_CS   5

// --- Onboard BOOT Button (GPIO 0) ---
#define BOOT_BTN 0

SPIClass touchSPI = SPIClass(VSPI);
SPIClass sdSPI    = SPIClass(HSPI);

XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
TFT_eSPI tft = TFT_eSPI();
Preferences prefs;

// --- Layout & State ---
const int HEADER_H = 48;
bool isInverted = false;
bool sdReady = false;
int currentDay = 5;
int viewedDay  = 5;
unsigned long lastClockDraw = 0;

bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  if (y >= tft.height()) return 0;
  tft.pushImage(x, y, w, h, bitmap);
  return 1;
}

void toggleInversion() {
  isInverted = !isInverted;
  tft.invertDisplay(isInverted);
  prefs.begin("advent", false);
  prefs.putBool("inv", isInverted);
  prefs.end();
}

void drawHeader() {
  tft.fillRect(0, 0, 320, HEADER_H, TFT_NAVY);
  tft.drawFastHLine(0, HEADER_H - 1, 320, TFT_GOLD);

  struct tm timeinfo;
  char timeStr[16] = "12:00:00 PM";
  char dateStr[24] = "Dec 5";

  if (getLocalTime(&timeinfo, 10)) {
    strftime(timeStr, sizeof(timeStr), "%I:%M:%S %p", &timeinfo);
    strftime(dateStr, sizeof(dateStr), "%b %d", &timeinfo);
    if (timeinfo.tm_mon == 11) {
      int newDay = constrain(timeinfo.tm_mday, 1, 25);
      if (newDay != currentDay && viewedDay == currentDay) {
        currentDay = newDay;
        viewedDay = newDay;
      } else {
        currentDay = newDay;
      }
    }
  }

  // 1. Digital Clock (Top Left)
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(timeStr, 10, 15, 4);

  // 2. Date & Currently Viewed Picture Day (Bottom Left)
  String subText = String(dateStr) + " | Pic: Dec " + String(viewedDay);
  if (viewedDay < currentDay) subText += " (Past)";
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.drawString(subText, 10, 38, 2);

  // 3. Clean Flush-Right Days Countdown (Top Right, now that INV is hidden!)
  int daysLeft = max(0, 25 - currentDay);
  String countText = (daysLeft == 0) ? "Christmas!" : (String(daysLeft) + "d left");
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(TFT_GOLD, TFT_NAVY);
  tft.drawString(countText, 310, 16, 4);

  // Subtle hint when viewing an older day
  if (viewedDay < currentDay) {
    tft.setTextColor(TFT_GREENYELLOW, TFT_NAVY);
    tft.drawString("Tap bar: Today", 310, 38, 2);
  }
}

void drawNavButtons() {
  if (currentDay <= 1) return;

  const int btnW = 62;
  const int btnH = 24;
  const int btnY = 240 - btnH - 6; // 6px margin from bottom

  tft.setTextDatum(MC_DATUM);

  // Styled "< Prev" Pill Button (Bottom Left)
  if (viewedDay > 1) {
    int btnX = 6;
    tft.fillRoundRect(btnX, btnY, btnW, btnH, 6, TFT_NAVY);
    tft.drawRoundRect(btnX, btnY, btnW, btnH, 6, TFT_GOLD);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("< Prev", btnX + btnW / 2, btnY + btnH / 2 + 1, 2);
  }

  // Styled "Next >" Pill Button (Bottom Right)
  if (viewedDay < currentDay) {
    int btnX = 320 - btnW - 6;
    tft.fillRoundRect(btnX, btnY, btnW, btnH, 6, TFT_NAVY);
    tft.drawRoundRect(btnX, btnY, btnW, btnH, 6, TFT_GOLD);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("Next >", btnX + btnW / 2, btnY + btnH / 2 + 1, 2);
  }
}

void showDayPicture(int dayNum) {
  viewedDay = constrain(dayNum, 1, currentDay);
  drawHeader();

  char filename[16];
  snprintf(filename, sizeof(filename), "/%02d.jpg", viewedDay);

  if (sdReady && SD.exists(filename)) {
    TJpgDec.drawSdJpg(0, HEADER_H, filename);
  } else {
    tft.fillRect(0, HEADER_H, 320, 240 - HEADER_H, TFT_DARKGREEN);
    tft.drawRect(8, HEADER_H + 8, 304, 176, TFT_GOLD);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_GOLD, TFT_DARKGREEN);
    tft.drawString("DECEMBER " + String(viewedDay), 160, HEADER_H + 65, 4);
    tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    tft.drawString(sdReady ? ("Missing " + String(filename)) : "Insert FAT32 SD (/01.jpg - /25.jpg)", 160, HEADER_H + 105, 2);
  }

  drawNavButtons();
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN, INPUT_PULLUP);

  // Load saved color inversion setting from NVS flash
  prefs.begin("advent", true);
  isInverted = prefs.getBool("inv", false);
  prefs.end();

  tft.init();
  tft.setRotation(1);
  tft.invertDisplay(isInverted);
  tft.setSwapBytes(true);
  tft.fillScreen(TFT_BLACK);

  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);

  sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (SD.begin(SD_CS, sdSPI)) {
    sdReady = true;
  }

  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 6000) {
    delay(200);
  }
  if (WiFi.status() == WL_CONNECTED) {
    configTzTime(TZ_INFO, "pool.ntp.org", "time.nist.gov");
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 2000) && timeinfo.tm_mon == 11) {
      currentDay = constrain(timeinfo.tm_mday, 1, 25);
    }
  }

  viewedDay = currentDay;
  showDayPicture(viewedDay);
}

void loop() {
  int prevCurrentDay = currentDay;

  if (millis() - lastClockDraw >= 1000) {
    lastClockDraw = millis();
    drawHeader();
    if (currentDay != prevCurrentDay) {
      showDayPicture(viewedDay);
    }
  }

  // Physical BOOT button on CYD also toggles color inversion anytime
  if (digitalRead(BOOT_BTN) == LOW) {
    delay(50);
    if (digitalRead(BOOT_BTN) == LOW) {
      toggleInversion();
      showDayPicture(viewedDay);
      while (digitalRead(BOOT_BTN) == LOW) delay(10);
    }
  }

  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int tx = constrain(map(p.x, 200, 3800, 0, 320), 0, 319);
    int ty = constrain(map(p.y, 240, 3800, 0, 240), 0, 239);

    // 1. Touch on top clock bar: Hold 1.5s to toggle INV, or quick-tap to jump back to Today
    if (ty <= HEADER_H) {
      unsigned long pressStart = millis();
      bool toggled = false;
      while (ts.touched()) {
        if (!toggled && millis() - pressStart >= 1500) {
          toggleInversion();
          showDayPicture(viewedDay);
          toggled = true;
        }
        delay(20);
      }
      if (!toggled && viewedDay != currentDay) {
        showDayPicture(currentDay);
      }
      delay(200);
      return;
    }

    // 2. Tap left or right half of picture area to step through days
    if (ty > HEADER_H) {
      if (tx < 160 && viewedDay > 1) {
        showDayPicture(viewedDay - 1);
      } else if (tx >= 160 && viewedDay < currentDay) {
        showDayPicture(viewedDay + 1);
      }
      delay(250);
    }
  }
}