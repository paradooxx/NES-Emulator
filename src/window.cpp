#include <graphics/window.h>

bool Window::window_init(const char* title, int width, int height)
{
    this->title = title;
    this->width = width;
    this->height = height;

    if(SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cerr << "SDL initialize failed: " << SDL_GetError() << std::endl;
        isRunning = false;
        return false;
    }

    if(TTF_Init() == -1)
    {
        std::cerr << "TTF initialization failed: " << TTF_GetError() << std::endl;

        return false;
    }

    window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_SHOWN);
    if(!window)
    {
        std::cerr << "Window creation field: " << SDL_GetError() << std::endl;
        isRunning = false;
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(!renderer)
    {
        std::cerr << "Renderer creation field: " << SDL_GetError() << std::endl;
        isRunning = false;
        return false;
    }

    isRunning = true;
    return true;
}

void Window::window_handle_events()
{
    SDL_Event event;
    while(SDL_PollEvent(&event))
    {
        if(event.type == SDL_QUIT)
        {
            isRunning = false;
        }
    }
}

void Window::window_clear(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    SDL_SetRenderDrawColor(renderer, red, green, blue, alpha);
    SDL_RenderClear(renderer);
}

void Window::window_display()
{
    SDL_RenderPresent(renderer);
}

void Window::window_cleanup()
{
    if (renderer)
    {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }

    if (window)
    {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    TTF_Quit();
    SDL_Quit();
}

bool Window::is_Running()
{
    return isRunning;
}

SDL_Renderer* Window::getRenderer()
{
    return renderer;
}
