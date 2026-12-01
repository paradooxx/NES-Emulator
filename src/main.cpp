#include <iostream>
#include <fstream>
#include <memory>
#include <SDL2/SDL.h>
#include <graphics/window.h>
#include <graphics/draw.h>
#include <graphics/nesdisplay.h>
#include <graphics/romloader.h>
#include <system/bus.h>
#include <system/cartridge.h>
#include <sound/audio.h>

int main(int argc, char** argv)
{
    Window window;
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

    Audio audio;
    audio.init(44100, 1024);

    RomLoaderGUI romLoader;
    bool showRomSelector = false;
    std::string currentRomPath = "";

    // Load ROM from command-line argument if provided, otherwise open GUI ROM selector
    if (argc > 1)
    {
        currentRomPath = argv[1];
        auto cart = std::make_shared<Cartridge>(currentRomPath);
        if (cart->isValid())
        {
            bus.insertCartridge(cart);
            bus.reset();
            std::cout << "Successfully loaded ROM: " << currentRomPath << std::endl;
        }
        else
        {
            std::cerr << "Invalid ROM file: " << currentRomPath << std::endl;
            showRomSelector = true;
            romLoader.setErrorMessage("Failed to load ROM: invalid format or unsupported mapper.");
        }
    }
    else
    {
        // No argument provided: open the ROM selector screen directly
        showRomSelector = true;
    }

    bool isPaused = false;
    bool fullViewMode = false;
    uint8_t selectedPalette = 0;

    uint32_t frameStartTime = 0;
    const int targetFrameDelay = 1000 / 60; // 60 FPS

    while (window.is_Running())
    {
        frameStartTime = SDL_GetTicks();
        bool hasActiveRom = (bus.cart && bus.cart->isValid());

        // When in ROM selection mode, render GUI screen and process file loading events
        if (showRomSelector)
        {
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_QUIT)
                {
                    window.window_cleanup();
                    return 0;
                }

                std::string selectedRom;
                if (romLoader.handleEvent(event, selectedRom, hasActiveRom))
                {
                    if (selectedRom.empty())
                    {
                        // User cancelled / resumed
                        showRomSelector = false;
                    }
                    else
                    {
                        auto cart = std::make_shared<Cartridge>(selectedRom);
                        if (cart->isValid())
                        {
                            bus.insertCartridge(cart);
                            bus.reset();
                            audio.clear();
                            currentRomPath = selectedRom;
                            showRomSelector = false;
                            isPaused = false;
                            romLoader.clearErrorMessage();
                            std::cout << "Successfully loaded ROM: " << selectedRom << std::endl;
                        }
                        else
                        {
                            romLoader.setErrorMessage("Failed to load ROM: invalid format or unsupported mapper.");
                        }
                    }
                }
            }

            // Draw ROM selector screen
            window.window_clear(20, 24, 32, 255);
            romLoader.render(draw, WINDOW_WIDTH, WINDOW_HEIGHT, hasActiveRom, currentRomPath);
            window.window_display();

            uint32_t frameElapsed = SDL_GetTicks() - frameStartTime;
            if (frameElapsed < targetFrameDelay)
            {
                SDL_Delay(targetFrameDelay - frameElapsed);
            }
            continue;
        }

        // Handle window events and shortcuts during gameplay
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                window.window_cleanup();
                return 0;
            }
            else if (event.type == SDL_DROPFILE)
            {
                // Support drag and drop directly onto the running game
                char* droppedFile = event.drop.file;
                if (droppedFile)
                {
                    auto cart = std::make_shared<Cartridge>(droppedFile);
                    if (cart->isValid())
                    {
                        bus.insertCartridge(cart);
                        bus.reset();
                        audio.clear();
                        currentRomPath = droppedFile;
                        isPaused = false;
                        std::cout << "Loaded dropped ROM: " << droppedFile << std::endl;
                    }
                    SDL_free(droppedFile);
                }
            }
            else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
            {
                int mx = event.button.x;
                int my = event.button.y;
                // Click on [Open ROM] button in top right
                if (mx >= 750 && mx <= 900 && my >= 6 && my <= 32)
                {
                    showRomSelector = true;
                    romLoader.refreshLocalRoms();
                    audio.clear();
                }
            }
            else if (event.type == SDL_KEYDOWN)
            {
                switch (event.key.keysym.sym)
                {
                case SDLK_ESCAPE:
                    window.window_cleanup();
                    return 0;

                case SDLK_o:
                case SDLK_F4:
                    // Open ROM loader GUI screen
                    showRomSelector = true;
                    romLoader.refreshLocalRoms();
                    audio.clear();
                    break;

                case SDLK_TAB:
                    // Toggle between inspector view and full game screen
                    fullViewMode = !fullViewMode;
                    break;

                case SDLK_F1:
                    // Cycle preview palette for pattern table visualizer
                    selectedPalette = (selectedPalette + 1) & 0x07;
                    break;

                case SDLK_F2:
                    // Toggle pause
                    isPaused = !isPaused;
                    audio.pause(isPaused);
                    break;

                case SDLK_F3:
                    // Step one full frame while paused
                    if (isPaused)
                    {
                        do {
                            bus.clock();
                        } while (!bus.ppu.frame_complete);
                        bus.ppu.frame_complete = false;
                        audio.queueSamples(bus.apu.drainSamples());
                    }
                    break;

                case SDLK_r:
                    // Reset emulator
                    bus.reset();
                    audio.clear();
                    break;

                default:
                    break;
                }
            }
        }

        // Poll keyboard for NES Controller 1 inputs
        const Uint8* keyState = SDL_GetKeyboardState(nullptr);
        bus.controller[0] = 0x00;
        if (keyState[SDL_SCANCODE_X] || keyState[SDL_SCANCODE_K])       bus.controller[0] |= 0x80; // A (Jump)
        if (keyState[SDL_SCANCODE_Z] || keyState[SDL_SCANCODE_J])       bus.controller[0] |= 0x40; // B (Shoot)
        if (keyState[SDL_SCANCODE_RSHIFT] || keyState[SDL_SCANCODE_C])  bus.controller[0] |= 0x20; // Select
        if (keyState[SDL_SCANCODE_RETURN])                              bus.controller[0] |= 0x10; // Start
        if (keyState[SDL_SCANCODE_UP] || keyState[SDL_SCANCODE_W])      bus.controller[0] |= 0x08; // Up
        if (keyState[SDL_SCANCODE_DOWN] || keyState[SDL_SCANCODE_S])    bus.controller[0] |= 0x04; // Down
        if (keyState[SDL_SCANCODE_LEFT] || keyState[SDL_SCANCODE_A])    bus.controller[0] |= 0x02; // Left
        if (keyState[SDL_SCANCODE_RIGHT] || keyState[SDL_SCANCODE_D])   bus.controller[0] |= 0x01; // Right

        // Handle title screen menu navigation with Up and Down arrows
        // Contra originally only toggles 1P/2P ($22) via the Select button ($4016 bit 5).
        // If we are on the interactive title menu ($18 == 1 && $FD == 0), route Up/Down to toggle the cursor,
        // but avoid doing so during the Konami code sequence ($3F == 2 or 3) so 30 lives still works.
        bool isTitleMenu = (bus.read(0x18, true) == 1 && bus.read(0xFD, true) == 0);
        if (isTitleMenu)
        {
            uint8_t currentOption = bus.read(0x22, true);
            uint8_t konamiStep = bus.read(0x3F, true);
            bool downPressed = (keyState[SDL_SCANCODE_DOWN] || keyState[SDL_SCANCODE_S]);
            bool upPressed = (keyState[SDL_SCANCODE_UP] || keyState[SDL_SCANCODE_W]);

            if (downPressed && currentOption == 0 && konamiStep != 2 && konamiStep != 3)
            {
                bus.controller[0] |= 0x20; // Select toggles cursor to 2 PLAYERS
            }
            else if (upPressed && currentOption == 1)
            {
                bus.controller[0] |= 0x20; // Select toggles cursor to 1 PLAYER
            }
        }

        // Emulation step: run until PPU finishes one frame
        if (!isPaused)
        {
            do {
                bus.clock();
            } while (!bus.ppu.frame_complete);
            bus.ppu.frame_complete = false;

            // Stream audio samples generated this frame to the audio device
            audio.queueSamples(bus.apu.drainSamples());
        }

        // Clear background
        window.window_clear(24, 26, 32, 255);

        if (fullViewMode)
        {
            // Centered large display
            int screenX = (WINDOW_WIDTH - (256 * 2)) / 2;
            int screenY = 30;

            draw.drawText("NES Screen View (Press TAB for Inspector)", screenX, 10, Color::WHITE);
            display.draw_screen(screenX, screenY, bus.ppu, 2);
            display.draw_instructions(screenX, screenY + 495, isPaused, selectedPalette);
        }
        else
        {
            // Inspector mode: Screen + Pattern Tables + Palettes + CPU
            draw.drawText("NES Screen (256x240 @ 2x)", 20, 15, Color::WHITE);
            display.draw_screen(20, 35, bus.ppu, 2);
            display.draw_instructions(20, 530, isPaused, selectedPalette);

            int rightX = 555;
            display.draw_pattern_tables(rightX, 40, bus.ppu, selectedPalette, 1);
            display.draw_palettes(rightX, 195, bus.ppu, selectedPalette);
            display.draw_cpu(rightX, 335, bus.cpu);
            display.draw_ram(rightX, 415, bus, 0x0000, 6, 8);
        }

        // Top-right clickable [ Open ROM (O) ] button
        draw.drawRect(750, 6, 150, 24, Color(35, 48, 70), true);
        draw.drawRect(750, 6, 150, 24, Color(75, 105, 155), false);
        draw.drawText("[ 📂 Open ROM (O) ]", 760, 10, Color(210, 230, 255));

        window.window_display();

        // Target 60 FPS
        uint32_t frameElapsed = SDL_GetTicks() - frameStartTime;
        if (frameElapsed < targetFrameDelay)
        {
            SDL_Delay(targetFrameDelay - frameElapsed);
        }
    }

    audio.cleanup();
    window.window_cleanup();
    return 0;
}
