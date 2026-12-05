#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace hp35keyboard {
class KeyboardReport {
 public:
  // Standard eight-byte report: modifiers, reserved byte, then six key usages.
  template <typename Emit>
  void accept(uint16_t handle, const uint8_t* bytes, size_t length, Emit emit) {
    if (length != 8 || bytes[1] != 0 || (handle_ && handle != handle_)) return;

    std::array<uint8_t, 6> keys;
    std::copy_n(bytes + 2, keys.size(), keys.begin());
    // HID error usages 1–3 indicate rollover or an invalid report.
    for (uint8_t key : keys) {
      if (key >= 1 && key <= 3) return;
    }

    const uint8_t modifiers = bytes[0];
    const bool shift = (modifiers & 0x22) != 0;
    const bool shortcut = (modifiers & 0xdd) != 0;
    const auto previous = previous_;
    if (handle_) previous_ = keys;
    for (uint8_t key : keys) {
      const char value = character(key, shift);
      if (!value) continue;
      handle_ = handle;
      previous_ = keys;
      if (!shortcut && std::find(previous.begin(), previous.end(), key) == previous.end()) {
        emit(value);
      }
    }
  }

 private:
  static char character(uint8_t key, bool shift) {
    if (key >= 0x04 && key <= 0x1d) return (shift ? 'A' : 'a') + key - 0x04;
    if (key >= 0x1e && key <= 0x27) return (shift ? "!@#$%^&*()" : "1234567890")[key - 0x1e];
    switch (key) {
      case 0x28: case 0x58: return '\n';
      case 0x2a: return '\b';
      case 0x2c: return ' ';
      case 0x2d: return shift ? '_' : '-';
      case 0x2e: return shift ? '+' : '=';
      case 0x36: return shift ? '<' : ',';
      case 0x37: return shift ? '>' : '.';
      case 0x38: return shift ? '?' : '/';
      case 0x54: return '/';
      case 0x55: return '*';
      case 0x56: return '-';
      case 0x57: return '+';
      case 0x62: return '0';
      case 0x63: return '.';
      default:
        if (key >= 0x59 && key <= 0x61) return '1' + key - 0x59;
        return '\0';
    }
  }

  uint16_t handle_ = 0;
  std::array<uint8_t, 6> previous_{};
};
}
