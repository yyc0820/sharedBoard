#include "canvas.h"

Canvas::Canvas(int w, int h)
    : m_w(w), m_h(h), m_hwnd(NULL),
      m_memDC(NULL), m_bmp(NULL),
      m_backupDC(NULL), m_backupBmp(NULL) {}

Canvas::~Canvas()
{
  if (m_bmp)
    DeleteObject(m_bmp);
  if (m_memDC)
    DeleteDC(m_memDC);
  if (m_backupBmp)
    DeleteObject(m_backupBmp);
  if (m_backupDC)
    DeleteDC(m_backupDC);
}

void Canvas::create(HWND hwnd)
{
  m_hwnd = hwnd;
  HDC hdc = GetDC(hwnd);

  m_memDC = CreateCompatibleDC(hdc);
  m_bmp = CreateCompatibleBitmap(hdc, m_w, m_h);
  SelectObject(m_memDC, m_bmp);

  RECT rc = {0, 0, m_w, m_h};
  HBRUSH br = CreateSolidBrush(RGB(255, 255, 255));
  FillRect(m_memDC, &rc, br);
  DeleteObject(br);

  SetBkMode(m_memDC, OPAQUE);
  SetBkColor(m_memDC, RGB(255, 255, 255));
  ReleaseDC(hwnd, hdc);
}

void Canvas::executeOp(const DrawOp &op)
{
  HPEN pen = NULL, oldPen = NULL;
  HBRUSH brush = NULL, oldBrush = NULL;

  switch (op.type())
  {
  case MSG_PEN:
  case MSG_LINE:
    pen = CreatePen(PS_SOLID, op.width(), RGB(op.r(), op.g(), op.b()));
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    MoveToEx(m_memDC, op.x1(), op.y1(), NULL);
    LineTo(m_memDC, op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    DeleteObject(pen);
    break;

  case MSG_RECT:
    pen = CreatePen(PS_SOLID, op.width(), RGB(op.r(), op.g(), op.b()));
    brush = (HBRUSH)GetStockObject(NULL_BRUSH);
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    oldBrush = (HBRUSH)SelectObject(m_memDC, brush);
    Rectangle(m_memDC, op.x1(), op.y1(), op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    SelectObject(m_memDC, oldBrush);
    DeleteObject(pen);
    break;

  case MSG_CIRCLE:
    pen = CreatePen(PS_SOLID, op.width(), RGB(op.r(), op.g(), op.b()));
    brush = (HBRUSH)GetStockObject(NULL_BRUSH);
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    oldBrush = (HBRUSH)SelectObject(m_memDC, brush);
    Ellipse(m_memDC, op.x1(), op.y1(), op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    SelectObject(m_memDC, oldBrush);
    DeleteObject(pen);
    break;

  case MSG_FILL_RECT:
    pen = CreatePen(PS_SOLID, op.width(), RGB(op.r(), op.g(), op.b()));
    brush = CreateSolidBrush(RGB(op.r(), op.g(), op.b()));
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    oldBrush = (HBRUSH)SelectObject(m_memDC, brush);
    Rectangle(m_memDC, op.x1(), op.y1(), op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    SelectObject(m_memDC, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
    break;

  case MSG_FILL_CIRCLE:
    pen = CreatePen(PS_SOLID, op.width(), RGB(op.r(), op.g(), op.b()));
    brush = CreateSolidBrush(RGB(op.r(), op.g(), op.b()));
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    oldBrush = (HBRUSH)SelectObject(m_memDC, brush);
    Ellipse(m_memDC, op.x1(), op.y1(), op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    SelectObject(m_memDC, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
    break;

  case MSG_ERASE:
    pen = CreatePen(PS_SOLID, op.width(), RGB(255, 255, 255));
    oldPen = (HPEN)SelectObject(m_memDC, pen);
    MoveToEx(m_memDC, op.x1(), op.y1(), NULL);
    LineTo(m_memDC, op.x2(), op.y2());
    SelectObject(m_memDC, oldPen);
    DeleteObject(pen);
    break;

  case MSG_CLEAR:
    clear();
    break;

  default:
    break;
  }
}

void Canvas::save()
{
  if (!m_backupDC)
  {
    HDC hdc = GetDC(m_hwnd);
    m_backupDC = CreateCompatibleDC(hdc);
    m_backupBmp = CreateCompatibleBitmap(hdc, m_w, m_h);
    SelectObject(m_backupDC, m_backupBmp);
    ReleaseDC(m_hwnd, hdc);
  }
  BitBlt(m_backupDC, 0, 0, m_w, m_h, m_memDC, 0, 0, SRCCOPY);
}

void Canvas::restore()
{
  if (m_backupDC)
  {
    BitBlt(m_memDC, 0, 0, m_w, m_h, m_backupDC, 0, 0, SRCCOPY);
  }
}

void Canvas::clear()
{
  RECT rc = {0, 0, m_w, m_h};
  HBRUSH br = CreateSolidBrush(RGB(255, 255, 255));
  FillRect(m_memDC, &rc, br);
  DeleteObject(br);
}

void Canvas::blitTo(HDC destDC, int destX, int destY)
{
  BitBlt(destDC, destX, destY, m_w, m_h, m_memDC, 0, 0, SRCCOPY);
}