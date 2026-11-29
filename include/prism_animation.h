#pragma once
#include <Arduino_GFX_Library.h>

namespace hp35prism {
// Full-black prism view. A minimal 5x7 bitmap font is projected onto a
// rotating vertical plane (perspective-like horizontal compression).
void begin(Arduino_GFX* lcd);
void tick(const char* result, bool error);
// Keep the three most recent executed calculator inputs (oldest first).
void recordInput(const char* token);
void clearHistory();
// `rotate stop` is the default at boot; `rotate start` resumes the animation.
void rotateStart();
void rotateStop();
bool isRotating();
void reset();
// Switch between dedicated LVGL screens (noop in non-LVGL fallback).
void setActive(bool active);
}
