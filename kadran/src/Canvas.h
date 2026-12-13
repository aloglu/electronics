#pragma once
#include "Paint.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

namespace deck {

struct ClipHeader {
  char magic[4];      // "KDN1"
  uint16_t width;     // 120 or 240
  uint16_t height;    // 120 or 240
  uint16_t frames;    // >= 1
  uint16_t fps;       // 1..30
  uint8_t flags;      // reserved
  uint8_t pad[3];
};
static_assert(sizeof(ClipHeader) == 16, "ClipHeader must be 16 bytes");

struct CanvasState {
  // Static 240x240 RGB565 framebuffer (allocated on demand in PSRAM/heap)
  uint16_t* frame = nullptr;
  bool hasArt = false;

  // Animated clip playback buffer (one frame in RAM, streamed from LittleFS)
  uint16_t* clipBuf = nullptr;
  uint16_t clipW = 0, clipH = 0, clipFrames = 0, clipFps = 10;
  uint16_t clipCur = 0;
  uint32_t clipLastMs = 0;
  bool hasClip = false;

  // Optional custom brand/emoji sprite (80x18 RGB565, 0x0001 = transparent key)
  static constexpr int brandW = 80;
  static constexpr int brandH = 18;
  static constexpr uint16_t brandKey = 0x0001;
  uint16_t brandSprite[brandW * brandH] = {};
  bool hasBrandSprite = false;

  // Clock overlay on Custom face: 0 = OFF, 1 = BOTTOM, 2 = TOP
  uint8_t overlay = 1;

  // Playful "Ping" note overlay (shown on any face until tap or timeout)
  char pingText[65] = {};
  uint32_t pingUntil = 0;

  // Pocket timer / Pomodoro (shown as a radial bezel ring on any face)
  bool timerActive = false;
  bool timerDone = false;
  uint32_t timerTotalMs = 0;
  uint32_t timerEndMs = 0;

  bool pingActive(uint32_t now) const {
    return pingText[0] != 0 && int32_t(pingUntil - now) > 0;
  }
  void clearPing() {
    pingText[0] = 0;
    pingUntil = 0;
  }
  void setPing(const char* msg, uint32_t now, uint32_t durationMs = 20000) {
    if (!msg || !msg[0]) { clearPing(); return; }
    size_t i = 0;
    for (; i < 64 && msg[i]; ++i) {
      char c = msg[i];
      pingText[i] = (c >= 32 && c <= 126) ? char(toupper((unsigned char)c)) : ' ';
    }
    pingText[i] = 0;
    pingUntil = now + durationMs;
  }
  void startTimer(uint32_t seconds, uint32_t now) {
    if (seconds == 0) { stopTimer(); return; }
    timerActive = true;
    timerDone = false;
    timerTotalMs = seconds * 1000UL;
    timerEndMs = now + timerTotalMs;
  }
  void stopTimer() {
    timerActive = false;
    timerDone = false;
    timerTotalMs = 0;
    timerEndMs = 0;
  }
  uint32_t timerRemainingMs(uint32_t now) const {
    if (!timerActive) return 0;
    int32_t rem = int32_t(timerEndMs - now);
    return rem > 0 ? uint32_t(rem) : 0;
  }
};

static CanvasState canvas;

// Draws custom full-color emoji/text sprite if set, otherwise crisp ASCII label
inline void drawBrand(int cx, int cy, const char* fallback, int spacing, int color) {
  if (canvas.hasBrandSprite) {
    int x0 = cx - CanvasState::brandW / 2;
    int y0 = cy - CanvasState::brandH / 2 + 3;
    for (int r = 0; r < CanvasState::brandH; ++r) {
      int yy = y0 + r;
      if (!visible(yy)) continue;
      const uint16_t* src = canvas.brandSprite + r * CanvasState::brandW;
      for (int c = 0; c < CanvasState::brandW; ++c) {
        uint16_t px = src[c];
        if (px != CanvasState::brandKey) dot(x0 + c, yy, px);
      }
    }
  } else if (fallback && fallback[0]) {
    label(cx, cy, fallback, 1, spacing, color);
  }
}

inline void drawCustom(const Moment& t) {
  if (canvas.hasClip && canvas.clipBuf && canvas.clipW > 0 && canvas.clipH > 0) {
    int yEnd = lo(240, topY + bandHeight);
    if (canvas.clipW == 240 && canvas.clipH == 240) {
      for (int y = topY; y < yEnd; ++y) {
        memcpy(pixels + (y - topY) * 240, canvas.clipBuf + y * 240, 240 * sizeof(uint16_t));
      }
    } else if (canvas.clipW == 120 && canvas.clipH == 120) {
      for (int y = topY; y < yEnd; ++y) {
        const uint16_t* src = canvas.clipBuf + (y >> 1) * 120;
        uint16_t* dst = pixels + (y - topY) * 240;
        for (int x = 0; x < 120; ++x) {
          uint16_t c = src[x];
          dst[x * 2] = c;
          dst[x * 2 + 1] = c;
        }
      }
    }
  } else if (canvas.hasArt && canvas.frame) {
    int yEnd = lo(240, topY + bandHeight);
    for (int y = topY; y < yEnd; ++y) {
      memcpy(pixels + (y - topY) * 240, canvas.frame + y * 240, 240 * sizeof(uint16_t));
    }
  } else {
    // Clean placeholder when no artwork is saved yet
    ring(120, 120, 108, 0x31A6);
    ring(120, 120, 96, 0x2104);
    label(120, 74, "CANVAS", 2, 3, amber);
    label(120, 112, "OPEN SETUP -> HUB", 1, 1, aqua);
    label(120, 130, "TO DRAW OR UPLOAD", 1, 1, aqua);
    label(120, 152, "PHOTO / GIF / CLIP", 1, 1, dim);
  }

  // Optional minimal digital clock overlay on custom art/clip
  if (canvas.overlay == 1 || canvas.overlay == 2) {
    int cy = (canvas.overlay == 1) ? 182 : 34;
    // Crisp dark pill with subtle amber border
    box(66, cy - 6, 108, 28, 0x0841);
    box(66, cy - 6, 108, 2, amber);
    box(66, cy + 20, 108, 2, amber);
    box(66, cy - 6, 2, 28, amber);
    box(172, cy - 6, 2, 28, amber);
    label(120, cy + 1, t.hm, 2, 2, 0xFFFF);
  }
}

inline void drawOverlays(uint32_t now) {
  // 1. Pocket Timer radial progress ring around outer bezel
  if (canvas.timerActive && canvas.timerTotalMs > 0) {
    uint32_t rem = canvas.timerRemainingMs(now);
    bool flash = (rem == 0) && (((now / 350) & 1) == 0);
    int col = (rem == 0) ? (flash ? 0xF800 : amber) : 0xE224; // vermilion / alert
    float frac = float(rem) / float(canvas.timerTotalMs);
    int steps = 120;
    int activeSteps = (rem == 0) ? steps : int(frac * steps + 0.5f);
    for (int i = 0; i < activeSteps; ++i) {
      float a = -tau * 0.25f + (tau * i) / steps;
      int x = 120 + int(cosf(a) * 114.0f);
      int y = 120 + int(sinf(a) * 114.0f);
      box(x - 1, y - 1, 3, 3, col);
    }
    // Small countdown badge near top
    char buf[12];
    uint32_t sec = (rem + 999) / 1000;
    if (rem == 0) strcpy(buf, "DONE!");
    else snprintf(buf, sizeof buf, "%02lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60));
    box(86, 12, 68, 16, 0x0841);
    box(86, 12, 68, 1, col);
    box(86, 27, 68, 1, col);
    label(120, 16, buf, 1, 2, 0xFFFF);
  }

  // 2. Ping note banner (up to 2 lines of 20 chars)
  if (canvas.pingActive(now)) {
    char line1[21] = {}, line2[21] = {};
    size_t len = strlen(canvas.pingText);
    if (len <= 20) {
      strcpy(line1, canvas.pingText);
    } else {
      size_t split = 20;
      for (size_t i = 20; i > 8; --i) {
        if (canvas.pingText[i] == ' ') { split = i; break; }
      }
      memcpy(line1, canvas.pingText, split);
      line1[split] = 0;
      const char* rest = canvas.pingText + split;
      while (*rest == ' ') ++rest;
      strncpy(line2, rest, 20);
      line2[20] = 0;
    }
    int bh = line2[0] ? 48 : 34;
    int by = 120 - bh / 2;
    box(24, by, 192, bh, 0x1082);
    box(24, by, 192, 2, amber);
    box(24, by + bh - 2, 192, 2, amber);
    box(24, by, 2, bh, amber);
    box(214, by, 2, bh, amber);
    if (line2[0]) {
      label(120, by + 11, line1, 1, 1, 0xFFFF);
      label(120, by + 27, line2, 1, 1, aqua);
    } else {
      label(120, by + 13, line1, 1, 1, 0xFFFF);
    }
  }
}

inline void drawHubScreen(const char* badge, const char* line1, const char* line2, const char* line3) {
  box(0, topY, 240, bandHeight, night);
  ring(120, 120, 112, 0x2186);
  label(120, 28, "KADRAN HUB", 2, 2, amber);
  box(74, 54, 92, 18, 0x1A68);
  label(120, 59, badge, 1, 2, 0xFFFF);
  if (line1 && line1[0]) label(120, 92, line1, 1, 1, aqua);
  if (line2 && line2[0]) label(120, 114, line2, 1, 1, 0xFFFF);
  if (line3 && line3[0]) label(120, 136, line3, 1, 1, green);
  label(120, 174, "TAP FOR CLOCK", 1, 1, amber);
  label(120, 190, "HOLD FOR SETUP", 1, 1, dim);
}

} // namespace deck
