#include <graphics/romloader.h>
#include <iostream>
#include <algorithm>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#pragma comment(lib, "comdlg32.lib")
#endif

RomLoaderGUI::RomLoaderGUI()
{
    refreshLocalRoms();
}

RomLoaderGUI::~RomLoaderGUI()
{
}

std::string RomLoaderGUI::getFilenameFromPath(const std::string& path)
{
    if (path.empty()) return "";
    size_t lastSlash = path.find_last_of("\\/");
    if (lastSlash != std::string::npos)
    {
        return path.substr(lastSlash + 1);
    }
    return path;
}

void RomLoaderGUI::refreshLocalRoms()
{
    localRoms.clear();

#ifdef _WIN32
    // Search local folders for .nes ROM files
    const std::vector<std::string> searchFolders = { "roms", "../roms", "." };

    for (const auto& folder : searchFolders)
    {
        std::string pattern = folder + "/*.nes";
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(pattern.c_str(), &findData);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                {
                    std::string fileName = findData.cFileName;
                    std::string fullPath = folder + "/" + fileName;

                    // Avoid duplicate entries if folders overlap
                    bool alreadyAdded = false;
                    for (const auto& existing : localRoms)
                    {
                        if (existing.displayName == fileName)
                        {
                            alreadyAdded = true;
                            break;
                        }
                    }

                    if (!alreadyAdded)
                    {
                        RomItem item;
                        item.path = fullPath;
                        item.displayName = fileName;
                        localRoms.push_back(item);
                    }
                }
            } while (FindNextFileA(hFind, &findData));
            FindClose(hFind);
        }
    }
#endif

    // Sort alphabetically for clean display
    std::sort(localRoms.begin(), localRoms.end(), [](const RomItem& a, const RomItem& b) {
        return a.displayName < b.displayName;
    });

    if (selectedIndex >= (int)localRoms.size())
    {
        selectedIndex = std::max(0, (int)localRoms.size() - 1);
    }
}

std::string RomLoaderGUI::openNativeFileDialog(SDL_Window* window)
{
#ifdef _WIN32
    char filename[MAX_PATH] = { 0 };
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = "NES ROM Files (*.nes)\0*.nes\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "nes";
    ofn.lpstrTitle = "Select NES ROM to Load";

    if (GetOpenFileNameA(&ofn))
    {
        return std::string(filename);
    }
#endif
    return "";
}

bool RomLoaderGUI::handleEvent(const SDL_Event& event, std::string& outSelectedRomPath, bool hasActiveRom)
{
    if (event.type == SDL_MOUSEMOTION)
    {
        int mx = event.motion.x;
        int my = event.motion.y;

        browseButtonHovered = (mx >= btnBrowseX && mx <= btnBrowseX + btnBrowseW &&
                               my >= btnBrowseY && my <= btnBrowseY + btnBrowseH);

        resumeButtonHovered = (hasActiveRom &&
                               mx >= btnResumeX && mx <= btnResumeX + btnResumeW &&
                               my >= btnResumeY && my <= btnResumeY + btnResumeH);

        // Check hover over local ROM list items
        int itemStartY = listY + 38;
        if (mx >= listX + 10 && mx <= listX + listW - 10 &&
            my >= itemStartY && my < itemStartY + (int)localRoms.size() * itemHeight)
        {
            hoveredIndex = (my - itemStartY) / itemHeight;
        }
        else
        {
            hoveredIndex = -1;
        }
        return false;
    }
    else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
    {
        int mx = event.button.x;
        int my = event.button.y;

        // Click on Browse Computer button
        if (mx >= btnBrowseX && mx <= btnBrowseX + btnBrowseW &&
            my >= btnBrowseY && my <= btnBrowseY + btnBrowseH)
        {
            std::string path = openNativeFileDialog();
            if (!path.empty())
            {
                outSelectedRomPath = path;
                return true;
            }
            return false;
        }

        // Click on Resume Game button
        if (hasActiveRom &&
            mx >= btnResumeX && mx <= btnResumeX + btnResumeW &&
            my >= btnResumeY && my <= btnResumeY + btnResumeH)
        {
            outSelectedRomPath = ""; // Empty path means cancel/resume
            return true;
        }

        // Click on local ROM item in list
        int itemStartY = listY + 38;
        if (mx >= listX + 10 && mx <= listX + listW - 10 &&
            my >= itemStartY && my < itemStartY + (int)localRoms.size() * itemHeight)
        {
            int index = (my - itemStartY) / itemHeight;
            if (index >= 0 && index < (int)localRoms.size())
            {
                outSelectedRomPath = localRoms[index].path;
                return true;
            }
        }
        return false;
    }
    else if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_UP:
        case SDLK_w:
            if (!localRoms.empty())
            {
                selectedIndex = (selectedIndex - 1 + (int)localRoms.size()) % (int)localRoms.size();
            }
            break;

        case SDLK_DOWN:
        case SDLK_s:
            if (!localRoms.empty())
            {
                selectedIndex = (selectedIndex + 1) % (int)localRoms.size();
            }
            break;

        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            if (!localRoms.empty() && selectedIndex >= 0 && selectedIndex < (int)localRoms.size())
            {
                outSelectedRomPath = localRoms[selectedIndex].path;
                return true;
            }
            break;

        case SDLK_b:
        case SDLK_o:
            {
                std::string path = openNativeFileDialog();
                if (!path.empty())
                {
                    outSelectedRomPath = path;
                    return true;
                }
            }
            break;

        case SDLK_ESCAPE:
            if (hasActiveRom)
            {
                outSelectedRomPath = ""; // Resume current game
                return true;
            }
            break;

        default:
            break;
        }
    }
    else if (event.type == SDL_DROPFILE)
    {
        char* droppedFile = event.drop.file;
        if (droppedFile)
        {
            outSelectedRomPath = std::string(droppedFile);
            SDL_free(droppedFile);
            return true;
        }
    }

    return false;
}

void RomLoaderGUI::render(Draw& draw, int windowWidth, int windowHeight, bool hasActiveRom, const std::string& currentRomPath)
{
    // Background fill
    draw.drawRect(0, 0, windowWidth, windowHeight, Color(20, 24, 32), true);

    // Header card
    int cardX = 140;
    int cardW = 640;
    draw.drawRect(cardX, 22, cardW, 64, Color(28, 34, 46), true);
    draw.drawRect(cardX, 22, cardW, 64, Color(60, 75, 105), false);

    draw.drawText("NES EMULATOR - LOAD GAME ROM", cardX + 175, 34, Color(90, 205, 255));
    draw.drawText("Choose a local game below, browse files on your computer, or drag & drop a .nes file",
                  cardX + 45, 58, Color(165, 175, 195));

    // Action buttons row
    btnBrowseX = cardX;
    btnBrowseY = 98;
    btnBrowseH = 40;

    if (hasActiveRom)
    {
        btnBrowseW = 390;
        btnResumeX = cardX + 410;
        btnResumeY = 98;
        btnResumeW = 230;
        btnResumeH = 40;

        // Resume game button
        Color resumeBg = resumeButtonHovered ? Color(42, 85, 55) : Color(28, 62, 40);
        Color resumeBorder = resumeButtonHovered ? Color(80, 235, 130) : Color(50, 145, 80);
        draw.drawRect(btnResumeX, btnResumeY, btnResumeW, btnResumeH, resumeBg, true);
        draw.drawRect(btnResumeX, btnResumeY, btnResumeW, btnResumeH, resumeBorder, false);
        draw.drawText("[ ▶ Resume Game (Esc) ]", btnResumeX + 32, btnResumeY + 12, Color::WHITE);
    }
    else
    {
        btnBrowseW = cardW;
    }

    // Browse computer button
    Color browseBg = browseButtonHovered ? Color(55, 78, 118) : Color(38, 50, 72);
    Color browseBorder = browseButtonHovered ? Color(100, 205, 255) : Color(70, 98, 142);
    draw.drawRect(btnBrowseX, btnBrowseY, btnBrowseW, btnBrowseH, browseBg, true);
    draw.drawRect(btnBrowseX, btnBrowseY, btnBrowseW, btnBrowseH, browseBorder, false);

    int browseTextX = hasActiveRom ? (btnBrowseX + 45) : (btnBrowseX + 170);
    draw.drawText("[ 📂 Browse Computer... (Press B or O) ]", browseTextX, btnBrowseY + 12, Color::WHITE);

    // Drag & Drop notice box
    int dropY = 150;
    draw.drawRect(cardX, dropY, cardW, 32, Color(24, 30, 42), true);
    draw.drawRect(cardX, dropY, cardW, 32, Color(50, 65, 90), false);
    draw.drawText("Tip: You can also drag and drop any .nes file into this window to load it immediately!",
                  cardX + 50, dropY + 8, Color(135, 175, 220));

    // Local ROMs list card
    listX = cardX;
    listY = 194;
    listW = cardW;
    listH = 300;
    itemHeight = 32;

    draw.drawRect(listX, listY, listW, listH, Color(26, 32, 44), true);
    draw.drawRect(listX, listY, listW, listH, Color(55, 70, 95), false);

    // Section header
    draw.drawText("AVAILABLE LOCAL ROMS (roms/ directory):", listX + 16, listY + 12, Color(255, 205, 80));

    int itemStartY = listY + 38;
    if (localRoms.empty())
    {
        draw.drawText("No .nes files found in the local roms/ folder.",
                      listX + 140, listY + 110, Color(175, 180, 195));
        draw.drawText("Click 'Browse Computer' above to select any ROM on your PC.",
                      listX + 90, listY + 140, Color(100, 190, 240));
    }
    else
    {
        int maxVisible = 7;
        for (int i = 0; i < (int)localRoms.size() && i < maxVisible; i++)
        {
            int itemY = itemStartY + (i * itemHeight);
            bool isSelected = (i == selectedIndex);
            bool isHovered = (i == hoveredIndex);

            if (isSelected || isHovered)
            {
                Color highlightBg = isSelected ? Color(42, 68, 105) : Color(34, 52, 78);
                Color highlightBorder = isSelected ? Color(85, 185, 255) : Color(60, 95, 140);
                draw.drawRect(listX + 10, itemY, listW - 20, itemHeight - 4, highlightBg, true);
                draw.drawRect(listX + 10, itemY, listW - 20, itemHeight - 4, highlightBorder, false);

                std::string label = "> " + localRoms[i].displayName;
                draw.drawText(label.c_str(), listX + 22, itemY + 6, Color(255, 255, 255));
                draw.drawText("[Enter / Click to Play]", listX + listW - 190, itemY + 6, Color(80, 220, 140));
            }
            else
            {
                std::string label = "   " + localRoms[i].displayName;
                draw.drawText(label.c_str(), listX + 22, itemY + 6, Color(205, 212, 225));
            }
        }
    }

    // Status or Error bar
    int statusY = 506;
    if (!errorMessage.empty())
    {
        draw.drawText(errorMessage.c_str(), cardX, statusY, Color::RED);
    }
    else if (hasActiveRom && !currentRomPath.empty())
    {
        std::string currentMsg = "Current loaded game: " + getFilenameFromPath(currentRomPath);
        draw.drawText(currentMsg.c_str(), cardX, statusY, Color(120, 215, 140));
    }

    // Bottom help controls
    draw.drawText("Controls: Up/Down Arrows / W/S: Select  |  Enter / Left-Click: Play  |  B/O: Browse Computer",
                  cardX + 20, 532, Color(150, 160, 175));
}
