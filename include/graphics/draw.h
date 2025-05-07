#pragma once

#include <graphics/color.h>
#include <graphics/window.h>

class Draw
{
public:
    Draw(Window* win) : window(win) {}
    ~Draw();

    bool loadFont(const std::string& path, int size);
    void drawPixel(int x, int y, const Color& color);
    void drawText(const char* text, int x, int y, const Color& color);

private:
    Window* window;
    TTF_Font* font = nullptr;
};