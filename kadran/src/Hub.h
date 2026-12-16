#pragma once
#include "Faces.h"
#include "Sync.h"
#include "Nap.h"
#include "WebApp.h"
#include "WebFaces.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <stdlib.h>

// Without the extra memory of the board, the Hub has so little room that it can lose the Wi-Fi
#if defined(ARDUINO_XIAO_ESP32S3) && !defined(BOARD_HAS_PSRAM)
#error "Add :PSRAM=opi to the board name, as in esp32:esp32:XIAO_ESP32S3:PSRAM=opi"
#endif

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

  uint32_t lastLink = 0;

  bool ensureFrame() {
    if (canvas.frame) return true;
    canvas.frame = allocPixels(240 * 240);
    if (canvas.frame) memset(canvas.frame, 0, 240 * 240 * sizeof(uint16_t));
    return canvas.frame != nullptr;
  }

  // A clip and the drawing use the same memory, because there is no room for both.
  // When the clip ends, the kept drawing comes back from the flash.
  void closeClip() {
    if (clipFile) clipFile.close();
    canvas.clipFrames = 0;
    canvas.clipCur = 0;
    canvas.clipBuf = nullptr;
    if (!canvas.hasClip) return;
    canvas.hasClip = false;
    if (!loadCanvas()) {
      canvas.hasArt = false;
      memset(canvas.frame, 0, 240 * 240 * 2);
    }
  }

  bool readClip() {
    size_t frameBytes = size_t(canvas.clipW) * canvas.clipH * 2;
    return clipFile.seek(sizeof(ClipHeader) + size_t(canvas.clipCur) * frameBytes) &&
           clipFile.read(reinterpret_cast<uint8_t*>(canvas.clipBuf), frameBytes) == frameBytes;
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
    if (!ensureFrame()) {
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
    canvas.clipBuf = canvas.frame;
    canvas.hasClip = true;
    canvas.hasArt = LittleFS.exists("/canvas.bin");
    if (readClip()) return true;
    closeClip();
    return false;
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

  // Show the kept clip or drawing again after a failed upload
  void restore() {
    if (canvas.hasClip) readClip();
    else loadCanvas();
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
    return readClip();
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
    j.reserve(2800);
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
    j += ",\"ssid\":\"";
    for (const char* p = sync.net.name; *p; ++p) {
      if (*p == '"' || *p == '\\') j += '\\';
      if (uint8_t(*p) >= 32) j += *p;
    }
    j += "\",\"wifiAuto\":";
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
    j += "\",\"known\":";
    j += sync.known() ? "true" : "false";
    j += ",\"now\":";
    j += (unsigned long)time(nullptr);
    j += ",\"plan\":[";
    for (int i = 0; i < plan.keep.count; ++i) {
      const Reminder& r = plan.keep.item[i];
      if (i) j += ',';
      j += '[';
      j += r.at;
      j += ',';
      j += r.days;
      j += ',';
      j += r.on;
      j += ",\"";
      j += r.text;
      j += "\"]";
    }
    j += "],\"sched\":{\"on\":";
    j += plan.keep.scheduled ? "true" : "false";
    j += ",\"list\":[";
    for (int i = 0; i < plan.keep.slots; ++i) {
      const Slot& s = plan.keep.slot[i];
      if (i) j += ',';
      j += '[';
      j += s.at;
      j += ',';
      j += s.face;
      j += ',';
      j += s.saver;
      j += ']';
    }
    j += "]},\"asleep\":";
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
    j += ",\"light\":";
    j += st.light ? "true" : "false";
    j += ",\"note\":\"";
    j += plan.note;
    j += "\",\"noteLeft\":";
    j += plan.noteLeft(now);
    j += ",\"due\":";
    j += plan.due ? __builtin_ctz(plan.due) : -1;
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
    j += "],\"caption\":\"";
    j += caption.who;
    j += "\",\"located\":";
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

  // "0,3,1" sets the theme or the option of each face
  void readList(const char* name, uint8_t* to, bool option) {
    String text = server.arg(name);
    const char* p = text.c_str();
    for (int i = 0; i < faceCount && *p; ++i) {
      char* end;
      long v = strtol(p, &end, 10);
      if (end == p) break;
      if (v >= 0 && v < (option ? faces[i].opts : faces[i].themes)) to[i] = uint8_t(v);
      p = *end == ',' ? end + 1 : end;
    }
    facePrefsDirty = true;
    dirty = true;
  }

  // Uploads go to a new file. The old drawing stays until the new one is complete.
  static constexpr const char* partFile = "/upload.tmp";
  bool keepUpload(const char* name) {
    if (uploadOk && LittleFS.rename(partFile, name)) return true;  // this replaces the old file
    if (fsReady && LittleFS.exists(partFile)) LittleFS.remove(partFile);
    uploadOk = false;
    return false;
  }

  State* boundState = nullptr;
  Sync* boundSync = nullptr;

  void bind(State& st, Sync& sync) {
    boundState = &st;
    boundSync = &sync;
  }

  void sendFile(const char* type, const uint8_t* data, size_t size) {
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("Connection", "close");
    server.send_P(200, type, reinterpret_cast<const char*>(data), size);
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

    // The drawing code for the browser. Its address changes with each version, so the phone can keep it.
    server.on("/faces.wasm", HTTP_GET, [this]() {
      lastActivity = millis();
      server.sendHeader("Content-Encoding", "gzip");
      server.sendHeader("Cache-Control", "public, max-age=31536000, immutable");
      server.sendHeader("Connection", "close");
      server.send_P(200, "application/wasm", reinterpret_cast<const char*>(webFacesGz), webFacesGzLen);
    });

    // So the phone can keep the Hub on its home screen, with an icon
    server.on("/app.webmanifest", HTTP_GET, [this]() { sendFile("application/manifest+json", appManifest, appManifestLen); });
    server.on("/icon.svg", HTTP_GET, [this]() { sendFile("image/svg+xml", iconSvg, iconSvgLen); });
    server.on("/icon.png", HTTP_GET, [this]() { sendFile("image/png", icon192, icon192Len); });
    server.on("/icon-512.png", HTTP_GET, [this]() { sendFile("image/png", icon512, icon512Len); });

    // One picture of the clip, for the phone
    server.on("/api/frame", HTTP_GET, [this]() {
      if (!canvas.hasClip || !canvas.clipBuf) { server.send(204, "text/plain", ""); return; }
      server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(canvas.clipBuf),
                    size_t(canvas.clipW) * canvas.clipH * 2);
    });

    // The page asks for the state again and again. Only a person who uses the page keeps the Hub on.
    server.on("/api/state", HTTP_GET, [this]() {
      if (!server.hasArg("quiet")) {
        lastActivity = millis();
        // The page is open, so the code on the screen has done its work
        if (showInfo) { showInfo = false; dirty = true; }
      }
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
      // Whole lists, so it does no harm when the same request comes twice
      if (server.hasArg("themes")) readList("themes", st.faceTheme, false);
      if (server.hasArg("opts")) readList("opts", st.faceOpt, true);
      if (server.hasArg("hmask")) {
        uint32_t mask = strtoul(server.arg("hmask").c_str(), nullptr, 10);
        uint32_t all = (1UL << faceCount) - 1;
        if ((mask & all) != all) { st.hiddenMask = mask & all; facePrefsDirty = true; }
      }
      if (server.hasArg("plan")) plan.setItems(server.arg("plan").c_str());
      if (server.hasArg("sched")) plan.setSlots(server.arg("sched").c_str(), faceCount);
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
      if (server.hasArg("light")) {
        st.light = server.arg("light").toInt() != 0;
        facePrefsDirty = dirty = true;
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
      // The name on LICHTENSTEIN. An empty value is allowed.
      if (server.hasArg("who")) {
        caption.set(server.arg("who").c_str());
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
      // "due" clears the reminder that shows now. A note with no text clears the note. 0 seconds means no limit.
      if (server.hasArg("due")) plan.dismiss(now);
      if (server.hasArg("text")) {
        uint32_t sec = server.hasArg("sec") ? uint32_t(server.arg("sec").toInt()) : 20;
        plan.setNote(server.arg("text").c_str(), sec, now);
      }
      canvas.clearPing();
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
      if (canvas.hasClip) {
        File f = LittleFS.open("/canvas.bin", "r");
        uint8_t part[1024];
        for (int n; f && (n = f.read(part, sizeof part)) > 0;)
          if (client.write(part, n) != size_t(n)) break;
        return;
      }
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
        if (!keepUpload("/canvas.bin")) {
          restore();
          dirty = true;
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
          uploadOk = fsReady && ensureFrame();
          if (uploadOk) {
            uploadFile = LittleFS.open(partFile, "w");
            if (!uploadFile) uploadOk = false;
          }
        } else if (up.status == UPLOAD_FILE_WRITE) {
          if (uploadOk && uploadBytes + up.currentSize <= 240 * 240 * 2) {
            memcpy(reinterpret_cast<uint8_t*>(canvas.frame) + uploadBytes, up.buf, up.currentSize);
            if (uploadFile.write(up.buf, up.currentSize) != up.currentSize) uploadOk = false;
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
          keepUpload("/canvas.bin");
          restore();
          dirty = true;
        }
      }
    );

    // Upload animated GIF/video clip bundle ("KDN1") directly to LittleFS
    server.on("/api/clip", HTTP_POST,
      [this]() {
        lastActivity = millis();
        // LittleFS cannot replace an open file
        if (clipFile) clipFile.close();
        bool kept = keepUpload("/clip.kdn");
        if (!loadClip() || !kept) {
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
          uploadOk = fsReady;
          if (uploadOk) {
            // Two long clips do not fit. Then the old one must go first.
            size_t need = size_t(server.arg("size").toInt()) + 16384;
            LittleFS.remove(partFile);
            if (LittleFS.totalBytes() - LittleFS.usedBytes() < need) {
              closeClip();
              LittleFS.remove("/clip.kdn");
              dirty = true;
            }
            uploadFile = LittleFS.open(partFile, "w");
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
          keepUpload("/clip.kdn");
        }
      }
    );

    // Upload 80x18 RGB565 dial brand sprite (for emoji / custom dial label)
    server.on("/api/brand", HTTP_POST,
      [this]() {
        lastActivity = millis();
        server.sendHeader("Connection", "close");
        constexpr size_t bytes = CanvasState::brandW * CanvasState::brandH * 2;
        if (uploadBytes != bytes) uploadOk = false;
        if (!keepUpload("/brand.bin") || !loadBrand()) {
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
          uploadOk = fsReady;
          if (uploadOk) {
            uploadFile = LittleFS.open(partFile, "w");
            if (!uploadFile) uploadOk = false;
          }
        } else if (up.status == UPLOAD_FILE_WRITE) {
          if (uploadOk && uploadBytes + up.currentSize <= bytes) {
            if (uploadFile.write(up.buf, up.currentSize) != up.currentSize) uploadOk = false;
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

    server.on("/api/brand", HTTP_GET, [this]() {
      if (!canvas.hasBrandSprite) { server.send(204, "text/plain", ""); return; }
      server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(canvas.brandSprite), sizeof canvas.brandSprite);
    });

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
        lastLink = now;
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
    // If the Wi-Fi goes away and does not come back by itself, join again
    if (!isAP) {
      if (WiFi.status() == WL_CONNECTED) {
        lastLink = now;
        String ip = WiFi.localIP().toString();
        if (ip != view.ip) { snprintf(view.ip, sizeof view.ip, "%s", ip.c_str()); if (showInfo) dirty = true; }
      } else if (now - lastLink >= 8000) {
        lastLink = now;
        WiFi.disconnect();
        WiFi.begin(boundSync->net.name, boundSync->net.key);
      }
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
