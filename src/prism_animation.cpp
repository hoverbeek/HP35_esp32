#include "prism_animation.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef HP35_USE_LVGL
#define HP35_USE_LVGL 0
#endif
#if HP35_USE_LVGL
#include <lvgl.h>
#endif

// The full 240x240 prism shows three inputs and a larger X-register value.
// On boot the content is stationary and face-on for photos; `rotate start`
// enables the four-second rotation. The LCD remains 180-degree rotated and
// horizontally pre-mirrored for the optical prism.
namespace hp35prism {
namespace {
constexpr int W = 240, H = 240;
constexpr uint32_t FRAME_MS = 40;
constexpr uint32_t REVOLUTION_MS = 4000;
// Four equally high rows: the three inputs and the X-register value
// share the same glyph scale on the complete 240-pixel prism display.
constexpr int ROW_HEIGHT = H / 4;
constexpr int HISTORY_TOP[3] = {0, ROW_HEIGHT, 2 * ROW_HEIGHT};
constexpr int HISTORY_HEIGHT = ROW_HEIGHT;
constexpr int X_TOP = 3 * ROW_HEIGHT;
constexpr int X_HEIGHT = ROW_HEIGHT;
constexpr int INPUT_CELL = 6; // Three history lines: 42-pixel-high glyphs.
constexpr int X_CELL = 4;     // Register label and its result: 28 pixels high.

uint32_t originMs = 0, previousFrame = 0;
// Start stationary and face-on, suitable for photographing the prism.
bool rotationEnabled = false;
float frozenSqueeze = 1.0f; // 0 degrees, or cos(45 degrees) for `rotate halv`.
char latestInputs[3][40] = {{0}};
char displayedValue[64] = "0";
bool hasError = false;

// Common 5x7 glyphs for both LVGL and the fallback direct-GFX renderer.
// The character's least-significant bit is the top LED-like pixel.
struct Glyph { char ch; uint8_t col[5]; };
const Glyph GLYPHS[] = {
  {'0',{0x3E,0x51,0x49,0x45,0x3E}},
  {'1',{0x00,0x42,0x7F,0x40,0x00}},
  {'2',{0x42,0x61,0x51,0x49,0x46}},
  {'3',{0x21,0x41,0x45,0x4B,0x31}},
  {'4',{0x18,0x14,0x12,0x7F,0x10}},
  {'5',{0x27,0x45,0x45,0x45,0x39}},
  {'6',{0x3C,0x4A,0x49,0x49,0x30}},
  {'7',{0x01,0x71,0x09,0x05,0x03}},
  {'8',{0x36,0x49,0x49,0x49,0x36}},
  {'9',{0x06,0x49,0x49,0x29,0x1E}},
  {'X',{0x63,0x14,0x08,0x14,0x63}},
  {'E',{0x7F,0x49,0x49,0x49,0x41}},
  {'-',{0x08,0x08,0x08,0x08,0x08}},
  {'+',{0x08,0x08,0x3E,0x08,0x08}},
  {'*',{0x14,0x08,0x3E,0x08,0x14}},
  {'/',{0x20,0x10,0x08,0x04,0x02}},
  {'=',{0x14,0x14,0x14,0x14,0x14}},
  {'<',{0x08,0x14,0x22,0x41,0x00}},
  {'>',{0x00,0x41,0x22,0x14,0x08}},
  {'.',{0x00,0x60,0x60,0x00,0x00}},
  {' ',{0,0,0,0,0}},
  {'a',{0x20,0x54,0x54,0x54,0x78}},
  {'b',{0x7F,0x48,0x44,0x44,0x38}},
  {'c',{0x38,0x44,0x44,0x44,0x20}},
  {'d',{0x38,0x44,0x44,0x48,0x7F}},
  {'e',{0x38,0x54,0x54,0x54,0x18}},
  {'f',{0x08,0x7E,0x09,0x01,0x02}},
  {'g',{0x08,0x54,0x54,0x54,0x3C}},
  {'h',{0x7F,0x08,0x04,0x04,0x78}},
  {'i',{0x00,0x44,0x7D,0x40,0x00}},
  {'j',{0x20,0x40,0x44,0x3D,0x00}},
  {'k',{0x7F,0x10,0x28,0x44,0x00}},
  {'l',{0x00,0x41,0x7F,0x40,0x00}},
  {'m',{0x7C,0x04,0x18,0x04,0x78}},
  {'n',{0x7C,0x08,0x04,0x04,0x78}},
  {'o',{0x38,0x44,0x44,0x44,0x38}},
  {'p',{0x7C,0x14,0x14,0x14,0x08}},
  {'q',{0x08,0x14,0x14,0x18,0x7C}},
  {'r',{0x7C,0x08,0x04,0x04,0x08}},
  {'s',{0x48,0x54,0x54,0x54,0x20}},
  {'t',{0x04,0x3F,0x44,0x40,0x20}},
  {'u',{0x3C,0x40,0x40,0x20,0x7C}},
  {'v',{0x1C,0x20,0x40,0x20,0x1C}},
  {'w',{0x3C,0x40,0x30,0x40,0x3C}},
  {'x',{0x44,0x28,0x10,0x28,0x44}},
  {'y',{0x0C,0x50,0x50,0x50,0x3C}},
  {'z',{0x44,0x64,0x54,0x4C,0x44}},
  {'?',{0x02,0x01,0x51,0x09,0x06}}
};

const uint8_t* bitmap(char ch) {
  for(const auto& glyph : GLYPHS) if(glyph.ch == ch) return glyph.col;
  if(ch >= 'A' && ch <= 'Z' && ch != 'X' && ch != 'E') {
    for(const auto& glyph : GLYPHS) if(glyph.ch == char(ch-'A'+'a')) return glyph.col;
  }
  return GLYPHS[sizeof(GLYPHS)/sizeof(GLYPHS[0])-1].col;
}

float rotationSqueeze(uint32_t now) {
  if (!rotationEnabled) return frozenSqueeze; // 0° or a fixed 45° photo view.
  const float phase = ((now-originMs)%REVOLUTION_MS)*(6.28318530718f/float(REVOLUTION_MS));
  return cosf(phase);
}

float brightness(float squeeze) {
  return 0.35f+0.65f*fabsf(squeeze);
}

// Each row is vertically centered in its allotted slot. Font size is chosen
// from both the available width and height, rather than a fixed character count.
// All glyph columns rotate around the same 120px axis: one rotating plane.
template<class DrawRect>
void projectedText(const char* str, int centerX, int rowTop, int rowHeight,
                   int maxWidth, int maxCell, float squeeze, DrawRect drawRect) {
  if(!str || !*str) return;
  const size_t len = strlen(str);
  int cell = maxCell;
  while(cell > 1 && (len*6U*unsigned(cell) > unsigned(maxWidth) || 7*cell > rowHeight-2)) {
    --cell;
  }
  const float width = float(len*6U*unsigned(cell));
  const int top = rowTop+(rowHeight-7*cell)/2;
  for(size_t i=0; i<len; ++i) {
    const uint8_t* glyph = bitmap(str[i]);
    for(int col=0; col<5; ++col) {
      const float left = float(centerX) + float(int(i)*6+col)*cell-width*0.5f;
      const float right = left+cell;
      int x1=int(roundf(W/2.0f+(left-W/2.0f)*squeeze));
      int x2=int(roundf(W/2.0f+(right-W/2.0f)*squeeze));
      if(x2<x1) {int tmp=x1;x1=x2;x2=tmp;}
      if(x2==x1) x2=x1+1;
      // Preserve the proven prism reflection optics of Phase 7.13.
      const int mirroredLeft=W-x2, mirroredRight=W-x1;
      for(int bit=0;bit<7;++bit) if(glyph[col]&(1U<<bit))
        drawRect(mirroredLeft,top+bit*cell,mirroredRight-mirroredLeft,cell);
    }
  }
}

template<class DrawRect>
void paintRows(float squeeze, DrawRect drawRect) {
  // Oldest input at the top, most recent immediately above X.
  for(int i=0;i<3;++i)
    projectedText(latestInputs[i],W/2,HISTORY_TOP[i],HISTORY_HEIGHT,230,INPUT_CELL,squeeze,drawRect);
  // The X label and X value have the same glyph height (28 px).
  // Positions are pre-mirrored to place the X label to the left through
  // the optical prism; longer results may shrink to fit the 200px field.
  projectedText("X",W-18,X_TOP,X_HEIGHT,24,X_CELL,squeeze,drawRect);
  projectedText(displayedValue,W-134,X_TOP,X_HEIGHT,200,X_CELL,squeeze,drawRect);
}
} // namespace

void recordInput(const char* token) {
  if(!token || !*token) return;
  memmove(latestInputs[0],latestInputs[1],sizeof(latestInputs[0])*2);
  snprintf(latestInputs[2],sizeof(latestInputs[2]),"%s",token);
}

void clearHistory() {
  memset(latestInputs,0,sizeof(latestInputs));
}

void rotateStart() {
  rotationEnabled = true;
  originMs = millis(); // Begin a fresh four-second revolution at face-on.
  previousFrame = 0;
}

void rotateStop() {
  rotationEnabled = false;
  frozenSqueeze = 1.0f; // Fully readable, face-on (0 degrees).
  previousFrame = 0;
}

void rotateHalv() {
  rotationEnabled = false;
  frozenSqueeze = 0.70710678118f; // cos(45 degrees), frozen mid-turn for photos.
  previousFrame = 0;
}

bool isRotating() { return rotationEnabled; }

#if HP35_USE_LVGL
namespace {
lv_obj_t* normalScreen=nullptr;
lv_obj_t* prismScreen=nullptr;
lv_obj_t* prismDrawing=nullptr;
Arduino_GFX* physicalScreen=nullptr; // Used only for a one-time transition clear.

void rect(lv_layer_t* layer,int x,int y,int width,int height,lv_color_t ink) {
  if(x<0){width+=x;x=0;}
  if(y<0){height+=y;y=0;}
  if(x+width>W)width=W-x;
  if(y+height>H)height=H-y;
  if(width<=0||height<=0)return;
  lv_draw_rect_dsc_t desc;
  lv_draw_rect_dsc_init(&desc);
  desc.bg_color=ink;
  desc.bg_opa=LV_OPA_COVER;
  desc.border_width=0;
  desc.radius=0;
  lv_area_t a={x,y,x+width-1,y+height-1};
  lv_draw_rect(layer,&desc,&a);
}

void drawPrism(lv_event_t* e) {
  lv_layer_t* layer=lv_event_get_layer(e);
  if(!layer)return;
  // Explicitly overwrite EVERY pixel before projecting text. The old normal
  // debugger screen can remain in the physical ST7789 framebuffer when a
  // transparent LVGL layer is only partially refreshed. In prism mode the
  // entire 240x240 scene must be black except for the illuminated glyphs.
  // Draw through LVGL (not Arduino_GFX) to keep a single display owner.
  rect(layer,0,0,W,H,lv_color_black());
  const float squeeze=rotationSqueeze(millis());
  const float light=brightness(squeeze);
  const lv_color_t ink=lv_color_make(uint8_t(255*light),
                                    uint8_t((hasError?75:213)*light),
                                    uint8_t((hasError?75:79)*light));
  paintRows(squeeze,[layer,ink](int x,int y,int w,int h){rect(layer,x,y,w,h,ink);});
}
} // namespace

void begin(Arduino_GFX* lcd) {
  physicalScreen=lcd;
  normalScreen=lv_screen_active();
  prismScreen=lv_obj_create(nullptr);
  lv_obj_remove_style_all(prismScreen);
  lv_obj_set_style_bg_color(prismScreen,lv_color_black(),0);
  lv_obj_set_style_bg_opa(prismScreen,LV_OPA_COVER,0);
  lv_obj_set_size(prismScreen,W,H);
  lv_obj_clear_flag(prismScreen,LV_OBJ_FLAG_SCROLLABLE);
  prismDrawing=lv_obj_create(prismScreen);
  lv_obj_remove_style_all(prismDrawing);
  lv_obj_set_pos(prismDrawing,0,0);
  lv_obj_set_size(prismDrawing,W,H);
  // This object paints its own complete black background. Nothing from the
  // normal LVGL header/tabs should appear through the prism layer.
  lv_obj_set_style_bg_color(prismDrawing,lv_color_black(),0);
  lv_obj_set_style_bg_opa(prismDrawing,LV_OPA_COVER,0);
  lv_obj_clear_flag(prismDrawing,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(prismDrawing,drawPrism,LV_EVENT_DRAW_MAIN,nullptr);
  reset();
}
void reset() {
  previousFrame=0;
  originMs=millis();
  if(prismDrawing)lv_obj_invalidate(prismDrawing);
}
void setActive(bool active) {
  lv_obj_t* next=active?prismScreen:normalScreen;
  if(next) {
    lv_screen_load(next);
    if(active) {
      // Hardware verification showed that a new LVGL screen and even a
      // full-frame black draw task can leave the previous light-blue UI in
      // ST7789 GRAM. Clear the panel once at the screen transition, BEFORE
      // LVGL's next synchronous refresh. Never draw directly in tick(), so
      // LVGL remains the only writer during ongoing animation.
      if(physicalScreen) physicalScreen->fillScreen(0x0000);
      reset();
    }
    lv_obj_invalidate(next);
    lv_refr_now(lv_display_get_default());
  }
}
void tick(const char* value,bool error) {
  if(!prismDrawing)return;
  const uint32_t now=millis();
  if(previousFrame && now-previousFrame<FRAME_MS)return;
  previousFrame=now;
  const char* source=(value&&*value)?value:"0";
  strncpy(displayedValue,source,sizeof(displayedValue)-1);
  displayedValue[sizeof(displayedValue)-1]=0;
  hasError=error;
  lv_obj_invalidate(prismDrawing); // Black background + all four rows in one LVGL pass.
}
#else
namespace {
Arduino_GFX* screen=nullptr;
void frame(uint32_t now) {
  screen->fillScreen(0x0000);
  const float squeeze=rotationSqueeze(now);
  const float light=brightness(squeeze);
  const uint8_t r=uint8_t(255*light);
  const uint8_t g=uint8_t((hasError?75:213)*light);
  const uint8_t b=uint8_t((hasError?75:79)*light);
  const uint16_t ink=((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3);
  paintRows(squeeze,[ink](int x,int y,int w,int h) {
    if(x>=W || y>=H || x+w<=0 || y+h<=0)return;
    if(x<0){w+=x;x=0;}
    if(y<0){h+=y;y=0;}
    if(x+w>W)w=W-x;
    if(y+h>H)h=H-y;
    if(w>0 && h>0)screen->fillRect(x,y,w,h,ink);
  });
}
} // namespace

void begin(Arduino_GFX* lcd) {screen=lcd;reset();}
void reset() {previousFrame=0;originMs=millis();if(screen)screen->fillScreen(0x0000);}
void tick(const char* value,bool error) {
  if(!screen)return;
  const uint32_t now=millis();
  if(previousFrame && now-previousFrame<FRAME_MS)return;
  previousFrame=now;
  const char* source=(value&&*value)?value:"0";
  strncpy(displayedValue,source,sizeof(displayedValue)-1);
  displayedValue[sizeof(displayedValue)-1]=0;
  hasError=error;
  frame(now);
}
void setActive(bool) {} // No LVGL screen in fallback mode.
#endif
} // namespace hp35prism
