// uiscale.h - one zoom factor for the whole APCAD GUI.
//
// X reports 96 dpi on high-density screens, so ROOT's GUI comes out tiny.
// Every pixel size in the GUI code (window and frame sizes, Resize(),
// layout paddings, font sizes) goes through UIS(), and the ROOT GUI fonts
// are scaled by ApplyUIScaleToRootFonts() before the GUI starts.
//
// Factor: environment variable APCAD_SCALE (e.g. APCAD_SCALE=1.5), default 2.

#ifndef APCAD_UISCALE_H
#define APCAD_UISCALE_H

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "TEnv.h"

inline double UIScale()
{
  static double s = [] {
    const char* e = std::getenv("APCAD_SCALE");
    double v = e ? std::atof(e) : 2.0;
    return (v > 0.25 && v < 8) ? v : 2.0;
  }();
  return s;
}

// scale a pixel size
inline int UIS(double px) { return int(std::lround(px * UIScale())); }

// scale the pixel-size field of an X font name ("-*-helvetica-bold-*-*-*-14-*-...");
// a wildcard size becomes the scaled default size (12)
inline const char* UIFont(const char* xlfd)
{
  static thread_local std::string out;
  std::string s(xlfd);
  // pixel size is the 7th field: after the 7th '-'
  size_t p = 0;
  for (int i = 0; i < 7 && p != std::string::npos; i++) p = s.find('-', p + (i ? 1 : 0));
  if (p == std::string::npos) return xlfd;
  size_t q = s.find('-', p + 1);
  if (q == std::string::npos) return xlfd;
  std::string field = s.substr(p + 1, q - p - 1);
  int px = (field == "*" || field.empty()) ? 12 : std::atoi(field.c_str());
  if (px <= 0) return xlfd;
  out = s.substr(0, p + 1) + std::to_string(UIS(px)) + s.substr(q);
  return out.c_str();
}

// must run before TApplication creates the GUI client
inline void ApplyUIScaleToRootFonts()
{
  const char* keys[] = {"Gui.DefaultFont", "Gui.MenuFont", "Gui.MenuHiFont", "Gui.DocFixedFont",
                        "Gui.DocPropFont", "Gui.IconFont",  "Gui.StatusFont"};
  const char* defaults[] = {"-*-helvetica-medium-r-*-*-12-*-*-*-*-*-iso8859-1",
                            "-*-helvetica-medium-r-*-*-12-*-*-*-*-*-iso8859-1",
                            "-*-helvetica-bold-r-*-*-12-*-*-*-*-*-iso8859-1",
                            "-*-courier-medium-r-*-*-12-*-*-*-*-*-iso8859-1",
                            "-*-helvetica-medium-r-*-*-12-*-*-*-*-*-iso8859-1",
                            "-*-helvetica-medium-r-*-*-10-*-*-*-*-*-iso8859-1",
                            "-*-helvetica-medium-r-*-*-10-*-*-*-*-*-iso8859-1"};
  for (int i = 0; i < 7; i++) {
    std::string cur = gEnv->GetValue(keys[i], defaults[i]);
    gEnv->SetValue(keys[i], UIFont(cur.c_str()));
  }
}

#endif
