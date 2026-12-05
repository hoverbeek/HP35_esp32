#pragma once
#include <Arduino_GFX_Library.h>

namespace hp35prism {
// Full-black prism view. A minimal 5x7 bitmap font is projected onto a
// rotating vertical plane (perspective-like horizontal compression).
void begin(Arduino_GFX* lcd);
void tick(const char* result, bool error);
void setKeyboardDraft(const char* draft);
// Keep the three most recent executed calculator inputs (oldest first).
void recordInput(const char* token);
void clearHistory();
// `rotate stop` is the default at boot; `rotate start` resumes the animation.
void rotateStart();
void rotateStop();
void rotateHalv(); // Hold the projected prism text at a 45-degree angle.
bool isRotating();
void reset();
// Prism uses direct ST7789 drawing; returning to normal resumes LVGL.
void setActive(bool active);
}
