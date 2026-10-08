#include <iostream>
#include <graphics/window.h>

#include <graphics/color.h>
#include <graphics/draw.h>

int main(int argc, char** argv)
{
    Window window;
    Draw draw(&window);
    
    if(!window.window_init("Demo", 800, 600))
    {
        std::cerr << "Failed to initialize the window.\n";
        return -1;
    }

    draw.loadFont("assets/fonts/arialbd.ttf", 24);
    
    while(true)
    {
        window.window_handle_events();

        if(!window.is_Running()) break;

        window.window_clear(50, 50, 150, 255);

        for(int i = 0 ; i < 200  ; i++)
        {
            draw.drawPixel(10, i, Color::RED);
        }
        draw.drawText("Hello SDL", 100, 100, Color::BLACK);

        window.window_display();
    }

    window.window_cleanup();
    std::cout << "Press Enter to exit...";
    std::cin.get();
    return 0;
}