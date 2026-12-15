#pragma once
#include "Faces.h"
#include "Sync.h"
#include "Nap.h"
#include "WebApp.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <stdlib.h>

namespace deck {

struct Hub {
  WebServer server{80};
  DNSServer dns;
  bool fsReady = false;
  bool active = false;
  bool connecting = false;
  bool serverStarted = false;
  bool routesRegistered = false;
  bool isAP = false;
  bool showInfo = false;
  bool dirty = false;
  bool facePrefsDirty = false;
  bool patchPending = false;
  uint16_t patchX = 0, patchY = 0, patchW = 0, patchH = 0;

  uint32_t connectStart = 0;
  uint32_t lastActivity = 0;
  // The Hub stops when no phone uses it for this time. SAVER makes it shorter.
  static uint32_t idleTimeoutMs(const State& st) { return (st.motion ? 10UL : 3UL) * 60000UL; }
  bool resting = false; // the radio rests between requests

  HubView view;
  uint32_t lastCount = 0;

  File clipFile;
  File uploadFile;
  size_t uploadBytes = 0;
  bool uploadOk = false;

  // Binary-safe streaming state for /api/patch
  uint8_t patchHdr[8] = {};
  size_t patchHdrLen = 0;
  uint16_t curPX = 0, curPY = 0, curPW = 0, curPH = 0;
  size_t patchPixelByte = 0;
  uint8_t patchLowByte = 0;
  bool patchHasLow = false;
  bool patchOk = false;

  static uint16_t* allocPixels(size_t count) {
    size_t bytes = count * sizeof(uint16_t);
#if defined(BOARD_HAS_PSRAM)
    uint16_t* p = static_cast<uint16_t*>(ps_malloc(bytes));
    if (p) return p;
#endif
    return static_cast<uint16_t*>(malloc(bytes));
  }

  bool ensureFrame() {
    if (canvas.frame) return true;
    canvas.frame = allocPixels(240 * 240);
    if (canvas.frame) memset(canvas.frame, 0, 240 * 240 * sizeof(uint16_t));
    return canvas.frame != nullptr;
  }

  void closeClip() {
    if (clipFile) clipFile.close();
    canvas.hasClip = false;
    canvas.clipFrames = 0;
    canvas.clipCur = 0;
  }

  bool loadClip() {
    closeClip();
    if (!fsReady || !LittleFS.exists("/clip.kdn")) return false;
    File f = LittleFS.open("/clip.kdn", "r");
    if (!f) return false;
    ClipHeader hdr;
    if (f.read(reinterpret_cast<uint8_t*>(&hdr), sizeof(hdr)) != sizeof(hdr)) {
      f.close();
      return false;
    }
    if (memcmp(hdr.magic, "KDN1", 4) != 0 ||
        !((hdr.width == 120 && hdr.height == 120) || (hdr.width == 240 && hdr.height == 240)) ||
        hdr.frames == 0 || hdr.fps == 0 || hdr.fps > 30) {
      f.close();
      return false;
    }
    size_t frameBytes = size_t(hdr.width) * hdr.height * 2;
    if (f.size() < sizeof(hdr) + frameBytes) {
      f.close();
      return false;
    }
    if (!canvas.clipBuf || canvas.clipW != hdr.width || canvas.clipH != hdr.height) {
      free(canvas.clipBuf);
      canvas.clipBuf = allocPixels(size_t(hdr.width) * hdr.height);
    }
    if (!canvas.clipBuf) {
      f.close();
      return false;
    }
    if (f.read(reinterpret_cast<uint8_t*>(canvas.clipBuf), frameBytes) != frameBytes) {
      f.close();
      return false;
    }
    clipFile = f;
    canvas.clipW = hdr.width;
    canvas.clipH = hdr.height;
    canvas.clipFrames = hdr.frames;
    canvas.clipFps = hdr.fps;
    canvas.clipCur = 0;
    canvas.clipLastMs = millis();
    canvas.hasClip = true;
    return true;
  }

  bool loadCanvas() {
    if (!fsReady || !LittleFS.exists("/canvas.bin")) return false;
    File f = LittleFS.open("/canvas.bin", "r");
    if (!f || f.size() != 240 * 240 * 2) {
      if (f) f.close();
      return false;
    }
    if (!ensureFrame()) {
      f.close();
      return false;
    }
    bool ok = f.read(reinterpret_cast<uint8_t*>(canvas.frame), 240 * 240 * 2) == 240 * 240 * 2;
    f.close();
    canvas.hasArt = ok;
    return ok;
  }

  bool loadBrand() {
    if (!fsReady || !LittleFS.exists("/brand.bin")) return false;
    constexpr size_t bytes = CanvasState::brandW * CanvasState::brandH * 2;
    File f = LittleFS.open("/brand.bin", "r");
    if (!f || f.size() != bytes) {
      if (f) f.close();
      return false;
    }
    bool ok = f.read(reinterpret_cast<uint8_t*>(canvas.brandSprite), bytes) == bytes;
    f.close();
    canvas.hasBrandSprite = ok;
    return ok;
  }

  void begin(Sync& sync) {
    fsReady = LittleFS.begin(true);
    if (sync.available) {
      uint8_t ov = sync.store.getUChar("overlay", 1);
      canvas.overlay = ov <= 2 ? ov : 1;
    }
    loadBrand();
    if (!loadClip()) {
      loadCanvas();
    }
  }

  bool stepClip(uint32_t now, bool animate) {
    if (!canvas.hasClip || !clipFile || canvas.clipFrames <= 1 || !animate) return false;
    uint32_t period = 1000UL / canvas.clipFps;
    if (now - canvas.clipLastMs < period) return false;
    canvas.clipLastMs = now;
    canvas.clipCur = (canvas.clipCur + 1) % canvas.clipFrames;
    size_t frameBytes = size_t(canvas.clipW) * canvas.clipH * 2;
    size_t offset = sizeof(ClipHeader) + size_t(canvas.clipCur) * frameBytes;
    if (!clipFile.seek(offset)) {
      canvas.clipCur = 0;
      clipFile.seek(sizeof(ClipHeader));
    }
    return clipFile.read(reinterpret_cast<uint8_t*>(canvas.clipBuf), frameBytes) == frameBytes;
  }

  void startAP(uint32_t now) {
    connecting = false;
    isAP = true;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    WiFi.softAP("KADRAN-HUB", nullptr, 6);
    IPAddress ip = WiFi.softAPIP();
    dns.start(53, "*", ip);
    MDNS.begin("kadran");
    view.mode = HubView::Direct;
    view.phone = false;
    snprintf(view.ip, sizeof view.ip, "%s", ip.toString().c_str());
    lastActivity = now;
    dirty = true;
    startServer();
  }

  void start(Sync& sync, uint32_t now) {
    sync.stop();
    nap.report();
    active = true;
    showInfo = true;
    lastActivity = now;
    dirty = true;
    if (sync.configured()) {
      connecting = true;
      isAP = false;
      connectStart = now;
      WiFi.persistent(false);
      WiFi.mode(WIFI_STA);
      resting = !boundState->motion;
      WiFi.setSleep(resting);
      WiFi.setAutoReconnect(true);
      WiFi.begin(sync.net.name, sync.net.key);
      view.mode = HubView::Joining;
      snprintf(view.name, sizeof view.name, "%s", sync.net.name);
    } else {
      startAP(now);
    }
  }

  void stop(State& st) {
    if (serverStarted) {
      server.stop();
      serverStarted = false;
    }
    if (isAP) {
      dns.stop();
      WiFi.softAPdisconnect(true);
    }
    MDNS.end();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    nap.restart();
    active = false;
    connecting = false;
    isAP = false;
    showInfo = false;
    st.hub = false;
    dirty = true;
  }

  void sendJsonState(const State& st, const Sync& sync, uint32_t now) {
    String j;
    j.reserve(1280);
    j += "{\"face\":";
    j += st.face;
    j += ",\"customFace\":";
    j += customFaceIndex;
    j += ",\"faces\":[";
    for (int i = 0; i < faceCount; ++i) {
      if (i) j += ',';
      j += '"';
      j += faces[i].name;
      j += '"';
    }
    j += "],\"twelve\":";
    j += st.twelve ? "true" : "false";
    j += ",\"motion\":";
    j += st.motion ? "true" : "false";
    j += ",\"rotation\":";
    j += (st.rotation & 3);
    j += ",\"overlay\":";
    j += canvas.overlay;
    j += ",\"wifiConfigured\":";
    j += sync.configured() ? "true" : "false";
    j += ",\"wifiAuto\":";
    j += st.wifi ? "true" : "false";
    j += ",\"wifiStatus\":\"";
    j += sync.status;
    j += '"';
    j += ",\"hubMode\":\"";
    j += isAP ? "AP" : "LAN";
    j += "\",\"ip\":\"";
    j += (isAP ? WiFi.softAPIP() : WiFi.localIP()).toString();
    j += "\",\"source\":\"";
    j += sync.source;
    j += "\",\"asleep\":";
    j += nap.before;
    j += ",\"driftMs\":";
    j += sync.driftMs;
    j += ",\"driftHours\":";
    j += String(sync.driftHours, 1);
    j += ",\"hasArt\":";
    j += canvas.hasArt ? "true" : "false";
    j += ",\"hasClip\":";
    j += canvas.hasClip ? "true" : "false";
    j += ",\"clipFrames\":";
    j += canvas.clipFrames;
    j += ",\"clipFps\":";
    j += canvas.clipFps;
    j += ",\"timerActive\":";
    j += canvas.timerActive ? "true" : "false";
    j += ",\"timerRemainingMs\":";
    j += canvas.timerRemainingMs(now);
    j += ",\"timerTotalMs\":";
    j += canvas.timerTotalMs;
    j += ",\"faceTheme\":[";
    for (int i = 0; i < faceCount; ++i) {
      if (i) j += ',';
      j += st.faceTheme[i];
    }
    j += "],\"faceOpt\":[";
    for (int i = 0; i < faceCount; ++i) {
      if (i) j += ',';
      j += st.faceOpt[i];
    }
    j += "],\"hiddenMask\":";
    j += st.hiddenMask;
    j += ",\"bootFace\":";
    j += int(st.bootFace);
    j += ",\"metroCode\":\"";
    j += st.metroCode;
    j += "\",\"dialText\":\"";
    j += st.dialText;
    j += "\",\"circuitTo\":\"";
    j += circuits.to;
    j += "\",\"circuitFrom\":\"";
    j += circuits.from;
    j += "\",\"circuitNames\":[";
    for (int i = 0; i < 3; ++i) {
      j += i ? ",\"" : "\"";
      j += circuits.names[i];
      j += '"';
    }
    j += "],\"located\":";
    j += sky.located ? "true" : "false";
    if (sky.located) {
      j += ",\"lat\":";
      j += String(sky.lat, 4);
      j += ",\"lon\":";
      j += String(sky.lon, 4);
    }
    j += ",\"sunRise\":";
    j += sky.rise;
    j += ",\"sunSet\":";
    j += sky.set;
    j += ",\"sunPolar\":";
    j += sky.polar;
    j += ",\"moonLit\":";
    j += String(sky.moonLit, 3);
    j += ",\"moonWaxing\":";
    j += sky.waxing ? "true" : "false";
    j += ",\"hasBrandSprite\":";
    j += canvas.hasBrandSprite ? "true" : "false";
    j += "}";
    server.sendHeader("Connection", "close");
    server.send(200, "application/json", j);
  }

  State* boundState = nullptr;
  Sync* boundSync = nullptr;

  void bind(State& st, Sync& sync) {
    boundState = &st;
    boundSync = &sync;
  }

  void startServer() {
    if (serverStarted) return;
    serverStarted = true;
    if (routesRegistered) {
      server.begin();
      return;
    }
    routesRegistered = true;

    server.on("/", HTTP_GET, [this]() {
      lastActivity = millis();
      server.sendHeader("Content-Encoding", "gzip");
      server.sendHeader("Cache-Control", "no-cache");
      server.sendHeader("Connection", "close");
      server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(webAppGz), webAppGzLen);
    });

    server.on("/api/state", HTTP_GET, [this]() {
      lastActivity = millis();
      sendJsonState(*boundState, *boundSync, millis());
    });

    server.on("/api/state", HTTP_POST, [this]() {
      uint32_t now = millis();
      lastActivity = now;
      State& st = *boundState;
      Sync& sync = *boundSync;

      if (server.hasArg("face")) {
        int f = server.arg("face").toInt();
        if (f >= 0 && f < faceCount) {
          st.face = f;
          st.row = -1;
          showInfo = false;
          dirty = true;
        }
      }
      if (server.hasArg("twelve")) {
        st.twelve = server.arg("twelve") == "1" || server.arg("twelve") == "true";
        dirty = true;
      }
      if (server.hasArg("motion")) {
        st.motion = server.arg("motion") == "1" || server.arg("motion") == "true";
        dirty = true;
      }
      if (server.hasArg("wifi") && sync.configured()) {
        // The clock gets the time after the Hub stops
        bool on = server.arg("wifi") == "1" || server.arg("wifi") == "true";
        if (on != st.wifi) {
          st.wifi = on;
          sync.reset(st);
          dirty = true;
        }
      }
      if (server.hasArg("rotation")) {
        int r = server.arg("rotation").toInt();
        if (r >= 0 && r <= 3) {
          st.rotation = uint8_t(r);
          dirty = true;
        }
      }
      if (server.hasArg("overlay")) {
        int ov = server.arg("overlay").toInt();
        if (ov >= 0 && ov <= 2) {
          canvas.overlay = uint8_t(ov);
          dirty = true;
        }
      }
      if (server.hasArg("fidx")) {
        int fi = server.arg("fidx").toInt();
        if (fi >= 0 && fi < faceCount) {
          if (server.hasArg("ftheme")) {
            int th = server.arg("ftheme").toInt();
            st.faceTheme[fi] = th >= 0 && th < faces[fi].themes ? uint8_t(th) : 0;
            facePrefsDirty = true;
            dirty = true;
          }
          if (server.hasArg("fopt")) {
            int op = server.arg("fopt").toInt();
            st.faceOpt[fi] = op >= 0 && op < faces[fi].opts ? uint8_t(op) : 0;
            facePrefsDirty = true;
            dirty = true;
          }
          if (server.hasArg("fhide")) {
            bool h = server.arg("fhide") == "1" || server.arg("fhide") == "true";
            if (h) st.hiddenMask |= (1UL << fi);
            else st.hiddenMask &= ~(1UL << fi);
            facePrefsDirty = true;
          }
        }
      }
      if (server.hasArg("bootFace")) {
        int bf = server.arg("bootFace").toInt();
        if (bf >= -1 && bf < faceCount) {
          st.bootFace = int8_t(bf);
          facePrefsDirty = true;
        }
      }
      if (server.hasArg("dtxt")) {
        String dt = server.arg("dtxt");
        dt.trim();
        dt.toUpperCase();
        memset(st.dialText, 0, sizeof st.dialText);
        // An empty label is allowed. It removes the text from the dial.
        size_t n = 0;
        for (size_t i = 0; i < dt.length() && n < 10; ++i) {
          char c = dt[i];
          if (c >= 32 && c <= 126 && c != '"' && c != '\\') st.dialText[n++] = c;
        }
        canvas.hasBrandSprite = false;
        if (fsReady && LittleFS.exists("/brand.bin")) LittleFS.remove("/brand.bin");
        facePrefsDirty = true;
        dirty = true;
      }
      // Dates and names for TIME CIRCUITS. An empty value is allowed.
      if (server.hasArg("tcto") && Circuits::setDate(circuits.to, server.arg("tcto").c_str())) facePrefsDirty = dirty = true;
      if (server.hasArg("tcfrom") && Circuits::setDate(circuits.from, server.arg("tcfrom").c_str())) facePrefsDirty = dirty = true;
      for (int i = 0; i < 3; ++i) {
        const char* key[3] = {"tcn0", "tcn1", "tcn2"};
        if (!server.hasArg(key[i])) continue;
        String name = server.arg(key[i]);
        name.trim();
        circuits.setName(i, name.c_str());
        facePrefsDirty = dirty = true;
      }
      if (server.hasArg("mcode")) {
        String mc = server.arg("mcode");
        mc.trim();
        mc.toUpperCase();
        // An empty code is allowed. METRO then shows the full date.
        if (mc.length() <= 3) {
          memset(st.metroCode, 0, sizeof st.metroCode);
          for (size_t i = 0; i < mc.length() && i < 3; ++i) {
            char c = mc[i];
            st.metroCode[i] = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ? c : 'X';
          }
          facePrefsDirty = true;
          dirty = true;
        }
      }
      if (server.hasArg("zone")) {
        String z = server.arg("zone");
        if (z.length() > 0 && z.length() < 100 && sync.available) {
          sync.store.putString("zone", z);
          setenv("TZ", z.c_str(), 1);
          tzset();
          sky.dayKey = -1;
          dirty = true;
        }
      }
      if (server.hasArg("loc")) {
        // "41.01,28.98" saves the location; an empty value removes it.
        if (sync.locate(server.arg("loc").c_str())) dirty = true;
      }
      if (server.hasArg("time")) {
        String ts = server.arg("time");
        if (setLocal(ts.c_str())) {
          sync.source = "PHONE TIME";
          dirty = true;
        }
      }
      if (server.hasArg("ssid") && server.hasArg("pass")) {
        String s = server.arg("ssid");
        String p = server.arg("pass");
        if (s.length() >= 1 && s.length() <= 32 && p.length() >= 8 && p.length() <= 63 && sync.available) {
          Network next;
          strcpy(next.name, s.c_str());
          strcpy(next.key, p.c_str());
          if (sync.store.putBytes("net", &next, sizeof next) == sizeof next) {
            sync.net = next;
            st.wifi = true;
            sync.reset(st);
            sync.save(st);
          }
        }
      }
      if (server.hasArg("forget") && server.arg("forget") == "1" && sync.available) {
        st.wifi = false;
        if (sync.store.isKey("net")) sync.store.remove("net");
        sync.net = Network{};
        sync.reset(st);
        sync.save(st);
      }
      if (server.hasArg("sleep") && server.arg("sleep") == "1") {
        server.send(200, "application/json", "{\"ok\":true,\"sleeping\":true}");
        delay(80);
        stop(st);
        return;
      }
      sendJsonState(st, sync, now);
    });

    server.on("/api/ping", HTTP_POST, [this]() {
      uint32_t now = millis();
      lastActivity = now;
      String txt = server.arg("text");
      uint32_t sec = server.hasArg("sec") ? uint32_t(server.arg("sec").toInt()) : 20;
      if (sec < 3) sec = 3;
      if (sec > 120) sec = 120;
      canvas.setPing(txt.c_str(), now, sec * 1000UL);
      showInfo = false;
      dirty = true;
      server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/timer", HTTP_POST, [this]() {
      uint32_t now = millis();
      lastActivity = now;
      uint32_t sec = server.hasArg("sec") ? uint32_t(server.arg("sec").toInt()) : 0;
      if (sec > 7200) sec = 7200;
      canvas.startTimer(sec, now);
      showInfo = false;
      dirty = true;
      sendJsonState(*boundState, *boundSync, now);
    });

    // Live dirty-rect RGB565 patch (binary-safe multipart upload) for real-time touch drawing
    server.on("/api/patch", HTTP_POST,
      [this]() {
        lastActivity = millis();
        server.sendHeader("Connection", "close");
        if (!patchOk || patchHdrLen < 8 || patchPixelByte != size_t(curPW) * curPH * 2) {
          server.send(400, "text/plain", "patch");
          return;
        }
        canvas.hasArt = true;
        bool switched = (boundState->face != customFaceIndex || boundState->menu() || showInfo);
        boundState->face = customFaceIndex;
        boundState->row = -1;
        showInfo = false;
        if (switched) {
          dirty = true;
          patchPending = false;
        } else if (!patchPending) {
          patchPending = true;
          patchX = curPX; patchY = curPY; patchW = curPW; patchH = curPH;
        } else {
          uint16_t x1 = lo(int(patchX), int(curPX));
          uint16_t y1 = lo(int(patchY), int(curPY));
          uint16_t x2 = hi(int(patchX + patchW), int(curPX + curPW));
          uint16_t y2 = hi(int(patchY + patchH), int(curPY + curPH));
          patchX = x1; patchY = y1; patchW = x2 - x1; patchH = y2 - y1;
        }
        server.send(200, "text/plain", "ok");
      },
      [this]() {
        HTTPUpload& up = server.upload();
        if (up.status == UPLOAD_FILE_START) {
          lastActivity = millis();
          patchHdrLen = 0;
          patchPixelByte = 0;
          patchHasLow = false;
          curPX = curPY = curPW = curPH = 0;
          patchOk = ensureFrame();
          if (patchOk && canvas.hasClip) closeClip();
        } else if (up.status == UPLOAD_FILE_WRITE && patchOk) {
          size_t idx = 0;
          while (patchHdrLen < 8 && idx < up.currentSize) {
            patchHdr[patchHdrLen++] = up.buf[idx++];
            if (patchHdrLen == 8) {
              curPX = patchHdr[0] | (uint16_t(patchHdr[1]) << 8);
              curPY = patchHdr[2] | (uint16_t(patchHdr[3]) << 8);
              curPW = patchHdr[4] | (uint16_t(patchHdr[5]) << 8);
              curPH = patchHdr[6] | (uint16_t(patchHdr[7]) << 8);
              if (curPW == 0 || curPH == 0 || curPX + curPW > 240 || curPY + curPH > 240) {
                patchOk = false;
                return;
              }
            }
          }
          if (patchHdrLen == 8 && idx < up.currentSize) {
            size_t totalBytes = size_t(curPW) * curPH * 2;
            while (idx < up.currentSize && patchPixelByte < totalBytes) {
              uint8_t b = up.buf[idx++];
              if (!patchHasLow) {
                patchLowByte = b;
                patchHasLow = true;
              } else {
                size_t pix = patchPixelByte >> 1;
                uint16_t row = pix / curPW;
                uint16_t col = pix % curPW;
                canvas.frame[size_t(curPY + row) * 240 + (curPX + col)] =
                    uint16_t(patchLowByte) | (uint16_t(b) << 8);
                patchHasLow = false;
              }
              patchPixelByte++;
            }
          }
        } else if (up.status == UPLOAD_FILE_ABORTED) {
          patchOk = false;
        }
      }
    );

    // Download current 240x240 RGB565 canvas so phone editor reloads existing art
    server.on("/api/canvas", HTTP_GET, [this]() {
      lastActivity = millis();
      if (!canvas.hasArt || !canvas.frame) {
        server.send(204, "text/plain", "");
        return;
      }
      server.setContentLength(240 * 240 * 2);
      server.send(200, "application/octet-stream", "");
      WiFiClient client = server.client();
      const uint8_t* ptr = reinterpret_cast<const uint8_t*>(canvas.frame);
      size_t left = 240 * 240 * 2;
      while (left > 0 && client.connected()) {
        size_t chunk = left > 4096 ? 4096 : left;
        size_t wrote = client.write(ptr, chunk);
        if (wrote == 0) break;
        ptr += wrote;
        left -= wrote;
      }
    });

    // Save full 240x240 RGB565 canvas (multipart upload) to RAM + LittleFS
    server.on("/api/canvas", HTTP_POST,
      [this]() {
        lastActivity = millis();
        if (!uploadOk) {
          server.send(400, "application/json", "{\"ok\":false}");
          return;
        }
        if (fsReady && LittleFS.exists("/clip.kdn")) LittleFS.remove("/clip.kdn");
        closeClip();
        canvas.hasArt = true;
        boundState->face = customFaceIndex;
        boundState->row = -1;
        showInfo = false;
        dirty = true;
        server.send(200, "application/json", "{\"ok\":true}");
      },
      [this]() {
        HTTPUpload& up = server.upload();
        if (up.status == UPLOAD_FILE_START) {
          lastActivity = millis();
          uploadBytes = 0;
          uploadOk = ensureFrame();
          if (uploadOk && fsReady) {
            uploadFile = LittleFS.open("/canvas.bin", "w");
          }
        } else if (up.status == UPLOAD_FILE_WRITE) {
          if (uploadOk && uploadBytes + up.currentSize <= 240 * 240 * 2) {
            memcpy(reinterpret_cast<uint8_t*>(canvas.frame) + uploadBytes, up.buf, up.currentSize);
            if (uploadFile) uploadFile.write(up.buf, up.currentSize);
            uploadBytes += up.currentSize;
          } else {
            uploadOk = false;
          }
        } else if (up.status == UPLOAD_FILE_END) {
          if (uploadFile) uploadFile.close();
          if (uploadBytes != 240 * 240 * 2) uploadOk = false;
        } else if (up.status == UPLOAD_FILE_ABORTED) {
          if (uploadFile) uploadFile.close();
          uploadOk = false;
        }
      }
    );

    // Upload animated GIF/video clip bundle ("KDN1") directly to LittleFS
    server.on("/api/clip", HTTP_POST,
      [this]() {
        lastActivity = millis();
        if (!uploadOk || !loadClip()) {
          server.send(400, "application/json", "{\"ok\":false}");
          return;
        }
        boundState->face = customFaceIndex;
        boundState->row = -1;
        showInfo = false;
        dirty = true;
        sendJsonState(*boundState, *boundSync, millis());
      },
      [this]() {
        HTTPUpload& up = server.upload();
        if (up.status == UPLOAD_FILE_START) {
          lastActivity = millis();
          uploadBytes = 0;
          closeClip();
          uploadOk = fsReady;
          if (uploadOk) {
            uploadFile = LittleFS.open("/clip.kdn", "w");
            if (!uploadFile) uploadOk = false;
          }
        } else if (up.status == UPLOAD_FILE_WRITE) {
          if (uploadOk && uploadFile) {
            if (uploadFile.write(up.buf, up.currentSize) != up.currentSize) uploadOk = false;
            else uploadBytes += up.currentSize;
          }
        } else if (up.status == UPLOAD_FILE_END) {
          if (uploadFile) uploadFile.close();
          if (uploadBytes < sizeof(ClipHeader)) uploadOk = false;
        } else if (up.status == UPLOAD_FILE_ABORTED) {
          if (uploadFile) uploadFile.close();
          uploadOk = false;
        }
      }
    );

    // Upload 80x18 RGB565 dial brand sprite (for emoji / custom dial label)
    server.on("/api/brand", HTTP_POST,
      [this]() {
        lastActivity = millis();
        server.sendHeader("Connection", "close");
        constexpr size_t bytes = CanvasState::brandW * CanvasState::brandH * 2;
        if (!uploadOk || uploadBytes != bytes) {
          server.send(400, "application/json", "{\"ok\":false}");
          return;
        }
        canvas.hasBrandSprite = true;
        dirty = true;
        server.send(200, "application/json", "{\"ok\":true}");
      },
      [this]() {
        constexpr size_t bytes = CanvasState::brandW * CanvasState::brandH * 2;
        HTTPUpload& up = server.upload();
        if (up.status == UPLOAD_FILE_START) {
          lastActivity = millis();
          uploadBytes = 0;
          uploadOk = true;
          if (fsReady) uploadFile = LittleFS.open("/brand.bin", "w");
        } else if (up.status == UPLOAD_FILE_WRITE) {
          if (uploadOk && uploadBytes + up.currentSize <= bytes) {
            memcpy(reinterpret_cast<uint8_t*>(canvas.brandSprite) + uploadBytes, up.buf, up.currentSize);
            if (uploadFile) uploadFile.write(up.buf, up.currentSize);
            uploadBytes += up.currentSize;
          } else {
            uploadOk = false;
          }
        } else if (up.status == UPLOAD_FILE_END) {
          if (uploadFile) uploadFile.close();
        } else if (up.status == UPLOAD_FILE_ABORTED) {
          if (uploadFile) uploadFile.close();
          uploadOk = false;
        }
      }
    );

    server.on("/api/canvas", HTTP_DELETE, [this]() {
      lastActivity = millis();
      closeClip();
      canvas.hasArt = false;
      if (canvas.frame) memset(canvas.frame, 0, 240 * 240 * 2);
      if (fsReady) {
        if (LittleFS.exists("/canvas.bin")) LittleFS.remove("/canvas.bin");
        if (LittleFS.exists("/clip.kdn")) LittleFS.remove("/clip.kdn");
      }
      dirty = true;
      server.send(200, "application/json", "{\"ok\":true}");
    });

    // Captive portal & fallback handler
    server.onNotFound([this]() {
      if (isAP) {
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/plain", "");
      } else {
        server.send(404, "text/plain", "Not found");
      }
    });

    server.begin();
  }

  void poll(State& st, uint32_t now) {
    if (!active) return;
    if (connecting) {
      if (WiFi.status() == WL_CONNECTED) {
        connecting = false;
        isAP = false;
        MDNS.begin("kadran");
        view.mode = HubView::Home;
        snprintf(view.ip, sizeof view.ip, "%s", WiFi.localIP().toString().c_str());
        lastActivity = now;
        dirty = true;
        startServer();
      } else if (int32_t(millis() - connectStart) >= 7000) {
        startAP(millis());
      }
      return;
    }
    // With SAVER on, the radio rests between requests. Its own network cannot do that.
    if (!isAP && resting == st.motion) {
      resting = !st.motion;
      WiFi.setSleep(resting);
    }
    if (isAP) {
      dns.processNextRequest();
      // Show the next code when a phone joins
      if (now - lastCount >= 500) {
        lastCount = now;
        bool phone = WiFi.softAPgetStationNum() > 0;
        if (phone != view.phone) { view.phone = phone; if (showInfo) dirty = true; }
      }
    }
    if (serverStarted) server.handleClient();
    if (active && int32_t(millis() - lastActivity) >= int32_t(idleTimeoutMs(st))) {
      stop(st);
    }
  }
};

} // namespace deck
