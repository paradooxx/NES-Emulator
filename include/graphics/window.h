#pragma once

#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <cstdint>
#include <iostream>

class Window
{
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    int width;
    int height;
    bool isRunning;
    const char* title;

public:
    bool window_init(const char* title, int width, int height);
    void window_handle_events();
    void window_clear(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
    void window_display();
    void window_cleanup();
    bool is_Running();

    // setter function
    SDL_Renderer* getRenderer();
};