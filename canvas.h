#ifndef CANVAS_GUARD_H
#define CANVAS_GUARD_H

#include <windows.h>
#include "protocol.h"

class Canvas
{
public:
  Canvas(int w, int h);
  ~Canvas();

  void create(HWND hwnd);
  void executeOp(const DrawOp &op);
  void save();
  void restore();
  void clear();
  void blitTo(HDC destDC, int destX, int destY);
  HDC getDC() const { return m_memDC; }
  int width() const { return m_w; }
  int height() const { return m_h; }

private:
  int m_w, m_h;
  HWND m_hwnd;
  HDC m_memDC;
  HBITMAP m_bmp;
  HDC m_backupDC;
  HBITMAP m_backupBmp;
};

#endif