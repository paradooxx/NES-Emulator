#pragma once

#include <graphics/color.h>
#include <graphics/window.h>
#include <unordered_map>

class Draw
{
public:
    Draw(Window* win) : window(win) {}
    ~Draw();

    bool loadFont(const std::string& path, int size);
    void drawPixel(int x, int y, const Color& color);
    void drawText(const char* text, int x, int y, const Color& color);
    void drawRect(int x, int y, int w, int h, const Color& color, bool fill = false);
    void drawBuffer(int x, int y, int width, int height, const uint32_t* pixels, int scale = 1);

private:
    Window* window;
    TTF_Font* font = nullptr;
    std::unordered_map<uint32_t, SDL_Texture*> textureMap;
};