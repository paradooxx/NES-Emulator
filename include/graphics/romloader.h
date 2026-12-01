#pragma once

#include <string>
#include <vector>
#include <SDL2/SDL.h>
#include <graphics/draw.h>
#include <graphics/color.h>

struct RomItem
{
    std::string path;
    std::string displayName;
};

class RomLoaderGUI
{
public:
    RomLoaderGUI();
    ~RomLoaderGUI();

    // Scan for local .nes ROM files in standard directories
    void refreshLocalRoms();

    // Open native Windows file browser dialog
    std::string openNativeFileDialog(SDL_Window* window = nullptr);

    // Event handling (keyboard, mouse clicks, drag & drop)
    // Returns true when an action was taken or a ROM was selected
    bool handleEvent(const SDL_Event& event, std::string& outSelectedRomPath, bool hasActiveRom);

    // Render the GUI screen
    void render(Draw& draw, int windowWidth, int windowHeight, bool hasActiveRom, const std::string& currentRomPath = "");

    void setErrorMessage(const std::string& msg) { errorMessage = msg; }
    void clearErrorMessage() { errorMessage.clear(); }

    const std::vector<RomItem>& getLocalRoms() const { return localRoms; }

private:
    std::vector<RomItem> localRoms;
    int selectedIndex = 0;
    int hoveredIndex = -1;
    bool browseButtonHovered = false;
    bool resumeButtonHovered = false;
    std::string errorMessage;

    // Button and list layout coordinates
    int btnBrowseX = 0, btnBrowseY = 0, btnBrowseW = 0, btnBrowseH = 0;
    int btnResumeX = 0, btnResumeY = 0, btnResumeW = 0, btnResumeH = 0;
    int listX = 0, listY = 0, listW = 0, listH = 0;
    int itemHeight = 32;

    std::string getFilenameFromPath(const std::string& path);
};
