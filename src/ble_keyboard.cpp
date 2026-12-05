#include "ble_keyboard.h"
#include "ble_keyboard_report.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_random.h>
#include <freertos/queue.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>

namespace hp35keyboard {
namespace {
constexpr uint32_t scanTimeMs = 5000;
constexpr size_t reportCapacity = 32;
constexpr unsigned queueCapacity = 16;
const NimBLEUUID hidServiceUuid(static_cast<uint16_t>(0x1812));
const NimBLEUUID reportUuid(static_cast<uint16_t>(0x2a4d));
const NimBLEUUID bootKeyboardInputUuid(static_cast<uint16_t>(0x2a22));

struct Report {
  uint16_t handle;
  size_t length;
  uint8_t bytes[reportCapacity];
};

QueueHandle_t reports = nullptr;
std::atomic<unsigned> droppedReports{0};
NimBLEClient* client = nullptr;
KeyboardReport keyReport;
bool reportLogging = false;
bool hadConnection = false;

class KeyboardCallbacks : public NimBLEClientCallbacks {
  uint32_t onPassKeyDisplay(NimBLEConnInfo&) override {
    const uint32_t passkey = esp_random() % 1000000;
    Serial0.printf("\r\nBluetooth pairing: type %06lu on the Bluetooth keyboard, then press Enter.\r\n",
                   static_cast<unsigned long>(passkey));
    return passkey;
  }
};

KeyboardCallbacks keyboardCallbacks;

void receiveReport(NimBLERemoteCharacteristic* characteristic, uint8_t* data,
                   size_t length, bool) {
  Report report{};
  report.handle = characteristic->getHandle();
  report.length = length;
  std::memcpy(report.bytes, data, std::min(length, reportCapacity));
  if (xQueueSend(reports, &report, 0) != pdTRUE) {
    ++droppedReports;
  }
}

bool startRadio() {
  if (NimBLEDevice::isInitialized()) return true;
  if (!reports) reports = xQueueCreate(queueCapacity, sizeof(Report));
  if (!reports || !NimBLEDevice::init("HP-35 ESP32-S3")) {
    Serial0.println("Bluetooth initialization failed.");
    return false;
  }

  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setMaxResults(64);
  return true;
}

void scanForKeyboards() {
  if (!startRadio()) return;
  if (client && client->isConnected()) {
    Serial0.println("A Bluetooth device is already connected. Use bt off before switching.");
    return;
  }

  Serial0.println("Scanning for Bluetooth LE devices for 5 seconds...");
  const auto results = NimBLEDevice::getScan()->getResults(scanTimeMs);
  unsigned connectable = 0;
  for (int i = 0; i < results.getCount(); ++i) {
    const auto* device = results.getDevice(i);
    if (!device->isConnectable()) continue;
    const auto name = device->getName();
    Serial0.printf("%d. %s [%s]%s\r\n", i + 1,
                   name.empty() ? "(unnamed)" : name.c_str(),
                   device->getAddress().toString().c_str(),
                   device->isAdvertisingService(hidServiceUuid) ? " HID" : "");
    ++connectable;
  }
  if (connectable) {
    Serial0.println("Use bt pair NUMBER with the number beside your keyboard.");
  } else {
    Serial0.println("No connectable devices found. Put the keyboard in pairing mode and try again.");
  }
}

unsigned subscribeToReports(NimBLERemoteService& service) {
  unsigned subscriptions = 0;
  for (auto* characteristic : service.getCharacteristics(true)) {
    const auto uuid = characteristic->getUUID();
    if (uuid != reportUuid && uuid != bootKeyboardInputUuid) continue;
    if (characteristic->canNotify() && characteristic->subscribe(true, receiveReport)) {
      ++subscriptions;
    }
  }
  return subscriptions;
}

void pairKeyboard(unsigned number) {
  if (!NimBLEDevice::isInitialized()) {
    Serial0.println("Run bt scan first.");
    return;
  }
  if (client && client->isConnected()) {
    Serial0.println("A Bluetooth device is already connected. Use bt off before switching.");
    return;
  }

  const auto results = NimBLEDevice::getScan()->getResults();
  const auto* device = number <= static_cast<unsigned>(results.getCount())
                           ? results.getDevice(number - 1) : nullptr;
  if (!device || !device->isConnectable()) {
    Serial0.println("Choose a device number from the latest bt scan.");
    return;
  }
  if (!client) {
    client = NimBLEDevice::createClient();
    if (!client) {
      Serial0.println("Could not allocate a Bluetooth client.");
      return;
    }
    client->setClientCallbacks(&keyboardCallbacks, false);
  }

  xQueueReset(reports);
  droppedReports = 0;
  keyReport = {};
  Serial0.printf("Connecting to %s...\r\n", device->getAddress().toString().c_str());
  if (!client->connect(device)) {
    Serial0.println("Connection failed. Put the keyboard back into pairing mode and rescan.");
    return;
  }
  auto* service = client->getService(hidServiceUuid);
  if (!service) {
    Serial0.println("This device did not expose a Bluetooth LE HID service.");
  } else if (!client->secureConnection()) {
    Serial0.println("Bluetooth pairing failed. Put the keyboard back into pairing mode and rescan.");
  } else {
    const unsigned subscriptions = subscribeToReports(*service);
    if (subscriptions && client->isConnected()) {
      Serial0.printf("Bluetooth HID connected. Listening on %u report characteristic(s).\r\n", subscriptions);
      return;
    }
    Serial0.println("Could not subscribe to Bluetooth HID reports.");
  }
  if (client->isConnected()) client->disconnect();
}
}

bool radioOn() {
  return NimBLEDevice::isInitialized();
}

bool handleCommand(const char* line) {
  if (std::strcmp(line, "bt") != 0 && std::strncmp(line, "bt ", 3) != 0) return false;

  unsigned number;
  char extra;
  if (std::strcmp(line, "bt scan") == 0) {
    scanForKeyboards();
  } else if (std::strncmp(line, "bt pair ", 8) == 0 &&
             line[8] >= '1' && line[8] <= '9' &&
             std::sscanf(line + 8, "%2u %c", &number, &extra) == 1) {
    pairKeyboard(number);
  } else if (std::strcmp(line, "bt status") == 0) {
    const char* status = client && client->isConnected() ? "connected"
                         : radioOn() ? "ready, no device connected" : "off";
    Serial0.printf("Bluetooth: %s\r\n", status);
  } else if (std::strcmp(line, "bt reports on") == 0 || std::strcmp(line, "bt reports off") == 0) {
    reportLogging = std::strcmp(line, "bt reports on") == 0;
    Serial0.printf("Bluetooth report logging: %s\r\n", reportLogging ? "on" : "off");
  } else if (std::strcmp(line, "bt off") == 0) {
    if (NimBLEDevice::deinit(true)) {
      client = nullptr;
      if (reports) xQueueReset(reports);
      droppedReports = 0;
      Serial0.println("Bluetooth off.");
    } else {
      Serial0.println("Could not stop Bluetooth.");
    }
  } else {
    Serial0.println("Usage: bt scan | bt pair NUMBER | bt status | bt reports on/off | bt off");
  }
  return true;
}

void poll(void (*onKey)(char)) {
  const bool connected = client && client->isConnected();
  if (!connected) {
    if (hadConnection) {
      keyReport = {};
      onKey('\0');
    }
    hadConnection = false;
    return;
  }
  hadConnection = true;

  const unsigned dropped = droppedReports.exchange(0);
  if (dropped) {
    xQueueReset(reports);
    keyReport = {};
    onKey('\0');
    Serial0.printf("BT HID reports dropped: %u. Partial command discarded.\r\n", dropped);
    return;
  }

  // Bound work per loop so a burst doesn't starve display updates or UART.
  for (unsigned i = 0; i < 4 && client && client->isConnected(); ++i) {
    Report report;
    if (xQueueReceive(reports, &report, 0) != pdTRUE) break;

    if (reportLogging) {
      char hex[reportCapacity * 3 + 1]{};
      const size_t count = std::min(report.length, reportCapacity);
      for (size_t j = 0; j < count; ++j) {
        std::snprintf(hex + j * 3, 4, " %02X", static_cast<unsigned>(report.bytes[j]));
      }
      Serial0.printf("BT HID handle=0x%04X len=%u:%s%s\r\n",
                     static_cast<unsigned>(report.handle), static_cast<unsigned>(report.length),
                     hex, report.length > count ? " ..." : "");
    }
    keyReport.accept(report.handle, report.bytes, report.length, onKey);
  }
}
}
