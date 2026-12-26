#pragma once
// The boot screen of every board with a display: the logo (Logo.h) with the name under it, until the interface draws.
#include "Hardware.h"
#include "Logo.h"
#include "Version.h"
#if defined(MM_HIRES) || defined(MM_MIDRES)
#include "Palette.h"
#endif
inline void drawSplash(Hardware& h) {
#if defined(MM_HIRES) || defined(MM_MIDRES)
  auto& d=h.canvas->screen;const uint16_t back=ColBack,mark=ColAccent,ink=ColInk; // the panel's own pixels
#elif defined(MM_COMPACT)
  auto& d=*h.canvas;const uint16_t back=0,mark=1,ink=1;
#else
  auto& d=*h.canvas;const uint16_t back=0x0862,mark=0x1e15,ink=0xe75d;
#endif
  const int w=d.width(),top=(d.height()-logo::Height-20)/2+(d.height()>200?-12:0),name=top+logo::Height+(d.height()>100?24:20);
  d.fillScreen(back);d.drawBitmap((w-logo::Width)/2,top,logo::bits,logo::Width,logo::Height,mark);
  h.font.begin(d);h.font.setFont(u8g2_font_10x20_t_cyrillic);h.font.setFontMode(1);
  h.font.setForegroundColor(ink);h.font.setCursor(w/2-40,name);h.font.print("MeshMesh");
  h.font.setFont(u8g2_font_6x13_t_cyrillic);h.font.setFontMode(1);
#if !defined(MM_COMPACT)
  h.font.setForegroundColor(0x8cf4);h.font.setCursor(w/2-int(strlen(MESHMM_VERSION))*3,name+22);h.font.print(MESHMM_VERSION);
#endif
}
