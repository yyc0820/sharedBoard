#include "toolbar.h"

Toolbar::Toolbar(int toolbarH, int canvasW)
    : m_toolbarH(toolbarH), m_canvasW(canvasW),
      m_tool(TOOL_PEN), m_color(RGB(0, 0, 0)), m_lineWidth(2)
{
  initButtons();
}

void Toolbar::initButtons()
{
  m_tools[0] = {TOOL_PEN, "Pen", {5, 4, 55, 28}};
  m_tools[1] = {TOOL_LINE, "Line", {60, 4, 110, 28}};
  m_tools[2] = {TOOL_RECT, "Rect", {115, 4, 165, 28}};
  m_tools[3] = {TOOL_CIRCLE, "Circle", {170, 4, 225, 28}};
  m_tools[4] = {TOOL_FILL_RECT, "FRect", {230, 4, 285, 28}};
  m_tools[5] = {TOOL_FILL_CIRCLE, "FCirc", {290, 4, 345, 28}};
  m_tools[6] = {TOOL_ERASER, "Eraser", {350, 4, 410, 28}};

  m_clearBtn = {420, 4, 480, 28};
  m_widthLabel = {495, 4, 535, 28};

  m_widths[0] = {1, {540, 4, 575, 28}};
  m_widths[1] = {3, {580, 4, 615, 28}};
  m_widths[2] = {5, {620, 4, 655, 28}};

  m_colors[0] = {RGB(0, 0, 0), {5, 34, 27, 56}};
  m_colors[1] = {RGB(220, 20, 20), {32, 34, 54, 56}};
  m_colors[2] = {RGB(0, 160, 0), {59, 34, 81, 56}};
  m_colors[3] = {RGB(30, 30, 220), {86, 34, 108, 56}};
  m_colors[4] = {RGB(230, 200, 0), {113, 34, 135, 56}};
  m_colors[5] = {RGB(160, 0, 160), {140, 34, 162, 56}};
  m_colors[6] = {RGB(240, 128, 0), {167, 34, 189, 56}};
  m_colors[7] = {RGB(0, 190, 190), {194, 34, 216, 56}};
  m_colors[8] = {RGB(128, 128, 128), {221, 34, 243, 56}};
  m_colors[9] = {RGB(255, 255, 255), {248, 34, 270, 56}};
}

void Toolbar::draw(HDC hdc, int winW)
{
  RECT bg = {0, 0, winW, m_toolbarH};
  FillRect(hdc, &bg, (HBRUSH)(COLOR_BTNFACE + 1));

  for (int i = 0; i < TOOL_COUNT; i++)
  {
    bool sel = (m_tool == m_tools[i].t);
    if (sel)
    {
      FillRect(hdc, &m_tools[i].r, (HBRUSH)(COLOR_HIGHLIGHT + 1));
      SetTextColor(hdc, RGB(255, 255, 255));
    }
    else
    {
      FillRect(hdc, &m_tools[i].r, (HBRUSH)(COLOR_BTNFACE + 1));
      SetTextColor(hdc, RGB(0, 0, 0));
    }
    SetBkMode(hdc, TRANSPARENT);
    DrawTextA(hdc, m_tools[i].name, -1, &m_tools[i].r,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    FrameRect(hdc, &m_tools[i].r, (HBRUSH)GetStockObject(DKGRAY_BRUSH));
  }

  SetTextColor(hdc, RGB(180, 0, 0));
  SetBkMode(hdc, TRANSPARENT);
  FillRect(hdc, &m_clearBtn, (HBRUSH)(COLOR_BTNFACE + 1));
  DrawTextA(hdc, "Clear", -1, &m_clearBtn,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
  FrameRect(hdc, &m_clearBtn, (HBRUSH)GetStockObject(DKGRAY_BRUSH));

  SetTextColor(hdc, RGB(0, 0, 0));
  DrawTextA(hdc, "W:", -1, &m_widthLabel,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

  for (int i = 0; i < WIDTH_COUNT; i++)
  {
    bool sel = (m_lineWidth == m_widths[i].w);
    if (sel)
    {
      FillRect(hdc, &m_widths[i].r, (HBRUSH)(COLOR_HIGHLIGHT + 1));
      SetTextColor(hdc, RGB(255, 255, 255));
    }
    else
    {
      FillRect(hdc, &m_widths[i].r, (HBRUSH)(COLOR_BTNFACE + 1));
      SetTextColor(hdc, RGB(0, 0, 0));
    }
    char buf[8];
    sprintf(buf, "%dpx", m_widths[i].w);
    DrawTextA(hdc, buf, -1, &m_widths[i].r,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    FrameRect(hdc, &m_widths[i].r, (HBRUSH)GetStockObject(DKGRAY_BRUSH));
  }

  for (int i = 0; i < COLOR_COUNT; i++)
  {
    HBRUSH br = CreateSolidBrush(m_colors[i].c);
    FillRect(hdc, &m_colors[i].r, br);
    DeleteObject(br);
    FrameRect(hdc, &m_colors[i].r, (HBRUSH)GetStockObject(DKGRAY_BRUSH));
    if (m_color == m_colors[i].c)
    {
      RECT outer = {
          m_colors[i].r.left - 2, m_colors[i].r.top - 2,
          m_colors[i].r.right + 2, m_colors[i].r.bottom + 2};
      HPEN p = CreatePen(PS_SOLID, 3, RGB(255, 140, 0));
      HPEN op = (HPEN)SelectObject(hdc, p);
      HBRUSH ob = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
      Rectangle(hdc, outer.left, outer.top, outer.right, outer.bottom);
      SelectObject(hdc, op);
      SelectObject(hdc, ob);
      DeleteObject(p);
    }
  }

  HPEN sepPen = CreatePen(PS_SOLID, 1, RGB(160, 160, 160));
  HPEN oldPen = (HPEN)SelectObject(hdc, sepPen);
  MoveToEx(hdc, 0, m_toolbarH - 1, NULL);
  LineTo(hdc, winW, m_toolbarH - 1);
  SelectObject(hdc, oldPen);
  DeleteObject(sepPen);
}

bool Toolbar::handleClick(int mx, int my)
{
  if (my >= m_toolbarH)
    return false;

  for (int i = 0; i < TOOL_COUNT; i++)
  {
    if (PtInRect(&m_tools[i].r, {mx, my}))
    {
      m_tool = m_tools[i].t;
      return true;
    }
  }
  if (PtInRect(&m_clearBtn, {mx, my}))
  {
    return true;
  }
  for (int i = 0; i < WIDTH_COUNT; i++)
  {
    if (PtInRect(&m_widths[i].r, {mx, my}))
    {
      m_lineWidth = m_widths[i].w;
      return true;
    }
  }
  for (int i = 0; i < COLOR_COUNT; i++)
  {
    if (PtInRect(&m_colors[i].r, {mx, my}))
    {
      m_color = m_colors[i].c;
      return true;
    }
  }
  return false;
}

MsgType Toolbar::toolToMsgType() const
{
  switch (m_tool)
  {
  case TOOL_PEN:
    return MSG_PEN;
  case TOOL_LINE:
    return MSG_LINE;
  case TOOL_RECT:
    return MSG_RECT;
  case TOOL_CIRCLE:
    return MSG_CIRCLE;
  case TOOL_FILL_RECT:
    return MSG_FILL_RECT;
  case TOOL_FILL_CIRCLE:
    return MSG_FILL_CIRCLE;
  case TOOL_ERASER:
    return MSG_ERASE;
  default:
    return MSG_PEN;
  }
}

bool Toolbar::isShapeTool() const
{
  return m_tool == TOOL_LINE || m_tool == TOOL_RECT ||
         m_tool == TOOL_CIRCLE || m_tool == TOOL_FILL_RECT ||
         m_tool == TOOL_FILL_CIRCLE;
}

const char *Toolbar::getToolName() const
{
  static const char *names[] = {
      "Pen", "Line", "Rect", "Circle", "FRect", "FCircle", "Eraser"};
  return names[m_tool];
}