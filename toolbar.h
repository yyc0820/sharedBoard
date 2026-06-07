#ifndef TOOLBAR_GUARD_H
#define TOOLBAR_GUARD_H

#include <windows.h>
#include "protocol.h"

enum Tool
{
  TOOL_PEN = 0,
  TOOL_LINE,
  TOOL_RECT,
  TOOL_CIRCLE,
  TOOL_FILL_RECT,
  TOOL_FILL_CIRCLE,
  TOOL_ERASER
};

class Toolbar
{
public:
  Toolbar(int toolbarH, int canvasW);

  void draw(HDC hdc, int winW);
  bool handleClick(int mx, int my);
  void setTool(Tool t) { m_tool = t; }
  Tool getTool() const { return m_tool; }
  COLORREF getColor() const { return m_color; }
  int getWidth() const { return m_lineWidth; }
  int getHeight() const { return m_toolbarH; }
  MsgType toolToMsgType() const;
  bool isShapeTool() const;
  const char *getToolName() const;

private:
  struct ToolBtn
  {
    Tool t;
    const char *name;
    RECT r;
  };
  struct ColorBtn
  {
    COLORREF c;
    RECT r;
  };
  struct WidthBtn
  {
    int w;
    RECT r;
  };

  int m_toolbarH;
  int m_canvasW;
  Tool m_tool;
  COLORREF m_color;
  int m_lineWidth;

  static const int TOOL_COUNT = 7;
  ToolBtn m_tools[TOOL_COUNT];
  static const int COLOR_COUNT = 10;
  ColorBtn m_colors[COLOR_COUNT];
  static const int WIDTH_COUNT = 3;
  WidthBtn m_widths[WIDTH_COUNT];
  RECT m_clearBtn;
  RECT m_widthLabel;

  void initButtons();
};

#endif
