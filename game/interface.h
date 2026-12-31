#pragma once

class GraphicWin;
class Scroll;

// The opening and closing animations of the windows, in interface.cpp.
void __cdecl slide_show(GraphicWin *window, int mode);
void __cdecl slide_hide(GraphicWin *window, int mode);
void __cdecl scroll_show(GraphicWin *window, Scroll *scroll);
void __cdecl scroll_hide(GraphicWin *window, Scroll *scroll);
