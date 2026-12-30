// Bluetooth sync. The protocol is described in PROTOCOL.md; the phone side is
// app/watchy.js. Everything except the code entry is refused until the phone
// has sent the 6-digit code shown on the watch.
#include "sync.h"
#include "../faces/faces.h"
#include "../store.h"
#include "../version.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_ota_ops.h>
#include <esp_random.h>
#include <mbedtls/sha256.h>

#define UUID_SERVICE "7a1e0001-5c4b-4d1f-9b6e-2f0c6d3a9e10"
#define UUID_CONTROL "7a1e0002-5c4b-4d1f-9b6e-2f0c6d3a9e10"
#define UUID_DATA "7a1e0003-5c4b-4d1f-9b6e-2f0c6d3a9e10"
#define UUID_STATUS "7a1e0004-5c4b-4d1f-9b6e-2f0c6d3a9e10"
#define UUID_INFO "7a1e0005-5c4b-4d1f-9b6e-2f0c6d3a9e10"

enum Op : uint8_t {
  OP_AUTH = 0x01, OP_SET_FACE = 0x10, OP_SET_TIME = 0x11, OP_SET_LAUNCH = 0x12, OP_SET_DETAILS = 0x13, OP_SET_FAVORITES = 0x14,
  OP_BEGIN = 0x20, OP_END = 0x21, OP_ABORT = 0x22, OP_CLOSE = 0x30, OP_DATA = 0x40,
};
enum Result : uint8_t {
  DONE = 0, NOT_ALLOWED = 1, BAD_REQUEST = 2, WRONG_STATE = 3, STORAGE = 4,
  CHECKSUM = 5, BAD_FIRMWARE = 6, LOW_BATTERY = 7, WRONG_CODE = 8,
};
enum Kind : uint8_t { KIND_NONE = 0, KIND_PHOTO = 1, KIND_FIRMWARE = 2 };

static const uint32_t IDLE_TIMEOUT = 2 * 60 * 1000;
static const int MAX_WRONG_CODES = 3;

struct Command { uint8_t len; uint8_t data[200]; };

static QueueHandle_t queue;
static SemaphoreHandle_t lock;
static NimBLECharacteristic *statusChar, *infoChar;
static volatile bool authed, connected, dropped;
static volatile uint32_t lastActivity;
static uint32_t code;

static struct {
  Kind kind;
  uint32_t size, received;
  uint8_t sha[32];
  bool failed;
  mbedtls_sha256_context hash;
  const esp_partition_t *part;
  esp_ota_handle_t ota;
  uint8_t photo[PHOTO_SIZE];
} tx;

static uint32_t u32(const uint8_t *p) {
  return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static void reply(uint8_t op, Result r, uint32_t value = 0) {
  uint8_t m[6] = {op, r, (uint8_t)value, (uint8_t)(value >> 8),
                  (uint8_t)(value >> 16), (uint8_t)(value >> 24)};
  statusChar->setValue(m, sizeof(m));
  statusChar->notify();
}

// ---- file transfer. Call these with the lock held. ----

static void cancelTransfer() {
  if (tx.kind == KIND_FIRMWARE) esp_ota_abort(tx.ota);
  if (tx.kind != KIND_NONE) mbedtls_sha256_free(&tx.hash);
  tx.kind = KIND_NONE;
}

static Result beginTransfer(const uint8_t *d, int len, const SyncHooks &hooks) {
  if (len != 37) return BAD_REQUEST;
  cancelTransfer();
  Kind kind = (Kind)d[0];
  tx.size = u32(d + 1);
  memcpy(tx.sha, d + 5, 32);
  if (kind == KIND_PHOTO) {
    if (tx.size != PHOTO_SIZE) return BAD_REQUEST;
  } else if (kind == KIND_FIRMWARE) {
    if (!hooks.batteryOk()) return LOW_BATTERY;
    tx.part = esp_ota_get_next_update_partition(nullptr);
    if (!tx.part || tx.size < 1024 || tx.size > tx.part->size) return BAD_FIRMWARE;
    // Erases as data arrives instead of blocking for seconds up front.
    if (esp_ota_begin(tx.part, OTA_WITH_SEQUENTIAL_WRITES, &tx.ota) != ESP_OK) return STORAGE;
  } else {
    return BAD_REQUEST;
  }
  mbedtls_sha256_init(&tx.hash);
  mbedtls_sha256_starts_ret(&tx.hash, 0);
  tx.received = 0;
  tx.failed = false;
  tx.kind = kind;
  return DONE;
}

static Result addChunk(const uint8_t *d, int len) {
  if (tx.kind == KIND_NONE || tx.failed) return WRONG_STATE;
  uint32_t offset = len > 4 ? u32(d) : UINT32_MAX;
  uint32_t n = len - 4;
  if (offset != tx.received || n > tx.size - tx.received) { tx.failed = true; return BAD_REQUEST; }
  d += 4;
  if (tx.kind == KIND_PHOTO) {
    memcpy(tx.photo + offset, d, n);
  } else {
    // 0xE9 starts every ESP32 app image. Checked before touching flash.
    if (offset == 0 && d[0] != 0xE9) { tx.failed = true; return BAD_FIRMWARE; }
    if (esp_ota_write(tx.ota, d, n) != ESP_OK) { tx.failed = true; return STORAGE; }
  }
  mbedtls_sha256_update_ret(&tx.hash, d, n);
  tx.received += n;
  return DONE;
}

static Result endTransfer() {
  if (tx.kind == KIND_NONE || tx.failed || tx.received != tx.size) {
    cancelTransfer();
    return WRONG_STATE;
  }
  uint8_t sum[32];
  mbedtls_sha256_finish_ret(&tx.hash, sum);
  if (memcmp(sum, tx.sha, 32) != 0) { cancelTransfer(); return CHECKSUM; }
  mbedtls_sha256_free(&tx.hash);
  Kind kind = tx.kind;
  tx.kind = KIND_NONE;
  if (kind == KIND_PHOTO) {
    if (!photoIsValid(tx.photo, PHOTO_SIZE)) return BAD_REQUEST;
    return savePhoto(tx.photo) ? DONE : STORAGE;
  }
  // esp_ota_end checks the image itself before we allow it to boot.
  if (esp_ota_end(tx.ota) != ESP_OK) return BAD_FIRMWARE;
  return esp_ota_set_boot_partition(tx.part) == ESP_OK ? DONE : STORAGE;
}

// ---- Bluetooth callbacks ----

class ServerEvents : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *server, NimBLEConnInfo &info) override {
    authed = false;
    connected = true;
    lastActivity = millis();
    server->updateConnParams(info.getConnHandle(), 12, 24, 0, 400);  // 15-30 ms, faster transfers
  }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override {
    authed = false;
    connected = false;
    dropped = true;
  }
};

class ControlEvents : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    NimBLEAttValue v = c->getValue();
    Command cmd;
    if (v.length() == 0 || v.length() > sizeof(cmd.data)) return;
    cmd.len = v.length();
    memcpy(cmd.data, v.data(), v.length());
    xQueueSend(queue, &cmd, 0);  // handled in runSync, not in the Bluetooth task
  }
};

class DataEvents : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    if (!authed) return;
    NimBLEAttValue v = c->getValue();
    xSemaphoreTake(lock, portMAX_DELAY);
    Result r = addChunk(v.data(), v.length());
    uint32_t received = tx.received;
    xSemaphoreGive(lock);
    lastActivity = millis();
    if (r != DONE) reply(OP_DATA, r, received);
  }
};

#ifdef ARDUINO_WATCHY_V15
#define BOARD "v15"
#else
#define BOARD "v20"
#endif

static void publishInfo(int battery) {
  // The phone page also looks for this exact text inside firmware files, to
  // refuse one built for the wrong board. Keep board and version together.
  String s = "{\"board\":\"" BOARD "\",\"version\":\"" FW_VERSION "\",\"protocol\":3,\"face\":" + String(config.face) + ",\"battery\":" + String(battery) +
             ",\"launch\":" + String(config.launchUtc) + ",\"favorites\":" + String(favoriteFaces()) + ",\"faces\":[";
  for (int i = 0; i < FACE_COUNT; i++) s += String(i ? "," : "") + "\"" + FACES[i].name + "\"";
  s += "]}";
  infoChar->setValue((const uint8_t *)s.c_str(), s.length());
}

void runSync(const SyncHooks &hooks) {
  queue = xQueueCreate(8, sizeof(Command));
  lock = xSemaphoreCreateMutex();
  authed = connected = dropped = false;
  tx.kind = KIND_NONE;
  code = 100000 + esp_random() % 900000;
  int wrongCodes = 0;
  bool restart = false, done = false;

  static ServerEvents serverEvents;
  static ControlEvents controlEvents;
  static DataEvents dataEvents;
  NimBLEDevice::init("Watchy");
  NimBLEDevice::setMTU(517);
  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(&serverEvents, false);
  server->advertiseOnDisconnect(true);
  NimBLEService *service = server->createService(UUID_SERVICE);
  service->createCharacteristic(UUID_CONTROL, NIMBLE_PROPERTY::WRITE)->setCallbacks(&controlEvents);
  service->createCharacteristic(UUID_DATA, NIMBLE_PROPERTY::WRITE)->setCallbacks(&dataEvents);
  statusChar = service->createCharacteristic(UUID_STATUS, NIMBLE_PROPERTY::NOTIFY);
  infoChar = service->createCharacteristic(UUID_INFO, NIMBLE_PROPERTY::READ);
  infoChar->setValue("{}");
  service->start();
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(UUID_SERVICE);
  adv->enableScanResponse(true);
  adv->setName("Watchy");
  adv->start();

  hooks.showCode(code);
  while (digitalRead(BACK_BTN_PIN) == HIGH) delay(10);  // the press that opened sync
  lastActivity = millis();

  while (!done && millis() - lastActivity < IDLE_TIMEOUT && digitalRead(BACK_BTN_PIN) == LOW) {
    if (dropped) {
      dropped = false;
      xSemaphoreTake(lock, portMAX_DELAY);
      cancelTransfer();
      xSemaphoreGive(lock);
      infoChar->setValue("{}");
    }
    Command cmd;
    if (!xQueueReceive(queue, &cmd, pdMS_TO_TICKS(50))) continue;
    uint8_t op = cmd.data[0];
    const uint8_t *d = cmd.data + 1;
    int len = cmd.len - 1;

    if (op == OP_AUTH) {
      if (len == 4 && u32(d) == code) {
        publishInfo(hooks.batteryPercent());
        authed = true;
        reply(op, DONE);
      } else {
        reply(op, WRONG_CODE);
        delay(200);
        if (++wrongCodes >= MAX_WRONG_CODES) done = true;
      }
      continue;
    }
    if (!authed) { reply(op, NOT_ALLOWED); continue; }
    lastActivity = millis();

    Result r = BAD_REQUEST;
    switch (op) {
    case OP_SET_FACE:
      if (len == 1 && d[0] < FACE_COUNT) { config.face = d[0]; saveConfig(); r = DONE; }
      break;
    case OP_SET_TIME: {
      if (len != 6) break;
      int16_t tz = d[4] | d[5] << 8;
      if (u32(d) < 1735689600UL || tz < -720 || tz > 840) break;  // before 2025, or no such zone
      config.tzMinutes = tz;
      saveConfig();
      hooks.setTime(u32(d), tz);
      r = DONE;
      break;
    }
    case OP_SET_LAUNCH: {
      if (len < 4 || len - 4 >= (int)sizeof(config.launchName)) break;
      config.launchUtc = u32(d);
      for (int i = 4; i < len; i++) config.launchName[i - 4] = d[i] >= 32 && d[i] < 127 ? d[i] : ' ';
      config.launchName[len - 4] = 0;
      config.detailsFor = 0;  // details never outlive their launch
      config.launchDetails[0] = 0;
      saveConfig();
      r = DONE;
      break;
    }
    case OP_SET_DETAILS: {
      if (len < 1 || len >= (int)sizeof(config.launchDetails) || !config.launchUtc) break;
      for (int i = 0; i < len; i++)
        config.launchDetails[i] = d[i] == '\n' || (d[i] >= 32 && d[i] < 127) ? d[i] : ' ';
      config.launchDetails[len] = 0;
      config.detailsFor = config.launchUtc;
      saveConfig();
      r = DONE;
      break;
    }
    case OP_SET_FAVORITES:
      if (len == 4 && setFavoriteFaces(u32(d))) { saveConfig(); r = DONE; }
      break;
    case OP_BEGIN: {
      if (len == 37 && d[0] == KIND_FIRMWARE) hooks.showMessage("Updating...", "Keep phone close");
      xSemaphoreTake(lock, portMAX_DELAY);
      r = beginTransfer(d, len, hooks);
      xSemaphoreGive(lock);
      break;
    }
    case OP_END: {
      xSemaphoreTake(lock, portMAX_DELAY);
      bool firmware = tx.kind == KIND_FIRMWARE;
      r = endTransfer();
      xSemaphoreGive(lock);
      if (r == DONE && firmware) restart = done = true;
      break;
    }
    case OP_ABORT:
      xSemaphoreTake(lock, portMAX_DELAY);
      cancelTransfer();
      xSemaphoreGive(lock);
      r = DONE;
      break;
    case OP_CLOSE:
      done = true;
      r = DONE;
      break;
    }
    lastActivity = millis();
    reply(op, r);
  }

  delay(300);  // let the last reply reach the phone
  NimBLEDevice::deinit(true);
  cancelTransfer();
  vQueueDelete(queue);
  vSemaphoreDelete(lock);
  if (restart) {
    hooks.showMessage("Update done", "Restarting...");
    esp_restart();
  }
}
