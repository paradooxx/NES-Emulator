#include <iostream>
#include <memory>
#include <SDL2/SDL.h>
#include <graphics/window.h>
#include <graphics/draw.h>
#include <graphics/nesdisplay.h>
#include <system/bus.h>
#include <system/cartridge.h>

int main(int argc, char** argv)
{
    Window window;
    // Window width and height chosen to fit 2x scaled NES screen plus debug inspector panel
    const int WINDOW_WIDTH = 920;
    const int WINDOW_HEIGHT = 580;

    if (!window.window_init("NES Emulator - 2C02 PPU Graphics", WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        std::cerr << "Failed to initialize SDL window.\n";
        return -1;
    }

    Draw draw(&window);
    draw.loadFont("assets/fonts/arial.ttf", 14);

    Bus bus;
    NESdisplay display(&draw);

    // If a .nes ROM was provided via command line, load it
    if (argc > 1)
    {
        auto cart = std::make_shared<Cartridge>(argv[1]);
        if (cart->isValid())
        {
            bus.insertCartridge(cart);
            bus.reset();
        }
    }

    bool isPaused = false;
    bool fullViewMode = false;
    uint8_t selectedPalette = 0;

    uint32_t frameStartTime = 0;
    const int targetFrameDelay = 1000 / 60; // 60 FPS target

    while (window.is_Running())
    {
        frameStartTime = SDL_GetTicks();

        // Handle window and keyboard events
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                window.window_cleanup();
                return 0;
            }
            else if (event.type == SDL_KEYDOWN)
            {
                switch (event.key.keysym.sym)
                {
                case SDLK_ESCAPE:
                    window.window_cleanup();
                    return 0;

                case SDLK_TAB:
                    // Toggle between inspector view and centered display
                    fullViewMode = !fullViewMode;
                    break;

                case SDLK_p:
                    // Cycle preview palette for pattern table visualizer (0..7)
                    selectedPalette = (selectedPalette + 1) & 0x07;
                    break;

                case SDLK_SPACE:
                    // Toggle pause
                    isPaused = !isPaused;
                    break;

                case SDLK_f:
                    // Step one full frame while paused
                    if (isPaused)
                    {
                        do {
                            bus.clock();
                        } while (!bus.ppu.frame_complete);
                        bus.ppu.frame_complete = false;
                    }
                    break;

                case SDLK_r:
                    // Reset emulator
                    bus.reset();
                    break;

                default:
                    break;
                }
            }
        }

        // Emulation step: run until PPU finishes a frame
        if (!isPaused)
        {
            do {
                bus.clock();
            } while (!bus.ppu.frame_complete);
            bus.ppu.frame_complete = false;
        }

        // Clear background with dark arcade tone
        window.window_clear(24, 26, 32, 255);

        if (fullViewMode)
        {
            // Centered large view mode
            int screenX = (WINDOW_WIDTH - (256 * 2)) / 2;
            int screenY = 30;

            draw.drawText("NES Screen View (Press TAB for Inspector)", screenX, 10, Color::WHITE);
            display.draw_screen(screenX, screenY, bus.ppu, 2);
            display.draw_instructions(screenX, screenY + 495, isPaused, selectedPalette);
        }
        else
        {
            // Full Developer Inspector mode
            // Left: Main NES Screen (256x240 @ 2x = 512x480)
            draw.drawText("NES Screen (256x240 @ 2x)", 20, 15, Color::WHITE);
            display.draw_screen(20, 35, bus.ppu, 2);
            display.draw_instructions(20, 530, isPaused, selectedPalette);

            // Right: Pattern Tables, Palettes, and CPU Status
            int rightX = 555;
            display.draw_pattern_tables(rightX, 40, bus.ppu, selectedPalette, 1);
            display.draw_palettes(rightX, 195, bus.ppu, selectedPalette);
            display.draw_cpu(rightX, 335, bus.cpu);
            display.draw_ram(rightX, 415, bus, 0x0000, 6, 8);
        }

        window.window_display();

        // 60 FPS frame rate cap
        uint32_t frameElapsed = SDL_GetTicks() - frameStartTime;
        if (frameElapsed < targetFrameDelay)
        {
            SDL_Delay(targetFrameDelay - frameElapsed);
        }
    }

    window.window_cleanup();
    return 0;
}