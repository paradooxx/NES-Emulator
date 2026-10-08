#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <graphics/draw.h>

Draw::~Draw()
{
    if (font)
    {
        TTF_CloseFont(font);
        font = nullptr;
    }

    for (auto& pair : textureMap)
    {
        if (pair.second)
        {
            SDL_DestroyTexture(pair.second);
        }
    }
    textureMap.clear();
}

void Draw::drawPixel(int x, int y, const Color& color)
{
    SDL_SetRenderDrawColor(window->getRenderer(), color.getR(), color.getG(), color.getB(), color.getA());
    SDL_RenderDrawPoint(window->getRenderer(), x, y);
}

void Draw::drawRect(int x, int y, int w, int h, const Color& color, bool fill)
{
    SDL_SetRenderDrawColor(window->getRenderer(), color.getR(), color.getG(), color.getB(), color.getA());
    SDL_Rect rect = { x, y, w, h };
    if (fill)
    {
        SDL_RenderFillRect(window->getRenderer(), &rect);
    }
    else
    {
        SDL_RenderDrawRect(window->getRenderer(), &rect);
    }
}

void Draw::drawBuffer(int x, int y, int width, int height, const uint32_t* pixels, int scale)
{
    if (!pixels || !window || !window->getRenderer()) return;

    // Cache texture by dimension so we don't reallocate every frame
    uint32_t key = (static_cast<uint32_t>(width) << 16) | static_cast<uint32_t>(height);
    SDL_Texture* tex = nullptr;

    auto it = textureMap.find(key);
    if (it != textureMap.end())
    {
        tex = it->second;
    }
    else
    {
        tex = SDL_CreateTexture(
            window->getRenderer(),
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            width, height
        );
        textureMap[key] = tex;
    }

    if (tex)
    {
        SDL_UpdateTexture(tex, nullptr, pixels, width * sizeof(uint32_t));
        SDL_Rect dstRect = { x, y, width * scale, height * scale };
        SDL_RenderCopy(window->getRenderer(), tex, nullptr, &dstRect);
    }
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
    if (!font || !text || text[0] == '\0') return;

    SDL_Color sdlColor = { color.getR(), color.getG(), color.getB(), color.getA() };
    SDL_Surface* surface = TTF_RenderText_Blended(font, text, sdlColor);

    if (!surface)
    {
        return;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(window->getRenderer(), surface);
    SDL_Rect dstrect = { x, y, surface->w, surface->h };
    SDL_FreeSurface(surface);

    if (texture)
    {
        SDL_RenderCopy(window->getRenderer(), texture, nullptr, &dstrect);
        SDL_DestroyTexture(texture);
    }
}