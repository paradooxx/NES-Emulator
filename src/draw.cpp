#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <graphics/draw.h>

Draw::~Draw()
{
    if (font)
        TTF_CloseFont(font);
}


void Draw::drawPixel(int x, int y, const Color& color)
{
    SDL_SetRenderDrawColor(window->getRenderer(), color.getR(), color.getG(), color.getB(), color.getA());
    SDL_RenderDrawPoint(window->getRenderer(), x, y);
}

bool Draw::loadFont(const std::string& path, int size)
{
    font = TTF_OpenFont(path.c_str(), size);
    if (!font)
    {
        // Try one level up if working directory is inside a build folder
        font = TTF_OpenFont(("../" + path).c_str(), size);
    }
    if (!font)
    {
        std::cerr << "Failed to load font: " << TTF_GetError() << std::endl;
        return false;
    }
    return true;
}

void Draw::drawText(const char* text, int x, int y, const Color& color)
{
    if(!font) return;

    SDL_Color sdlColor = { color.getR(), color.getG(), color.getB(), color.getA()};
    SDL_Surface* surface = TTF_RenderText_Blended(font, text, sdlColor);

    if(!surface)
    {
        std::cerr << "Text render failed: " << TTF_GetError() << std::endl;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(window->getRenderer(), surface);
    SDL_Rect dstrect = {x, y, surface->w, surface->h};
    SDL_FreeSurface(surface);

    if(texture)
    {
        SDL_RenderCopy(window->getRenderer(), texture, nullptr, &dstrect);
        SDL_DestroyTexture(texture);
    }
}