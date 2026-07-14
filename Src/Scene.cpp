#include "Scene.h"
#include "IScene.h"

#include "LFileReader.h"

#include <filesystem>
#include <string>

void LoadScene(SCENE_DESC* pDesc, SCENE_SOURCE* pSource) {
    // Convert UTF-8 narrow string to wide path for correct filesystem handling
    std::wstring widePath = Utf8ToWide(pDesc->szFileName);
    std::filesystem::path filePath = widePath;

    auto dir = filePath.parent_path();
    auto mapName = filePath.stem();

    // Convert back to UTF-8 narrow strings for storage
    WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, pSource->szDir, MAX_PATH, nullptr, nullptr);
    WideCharToMultiByte(CP_UTF8, 0, mapName.c_str(), -1, pSource->szMapName, MAX_PATH, nullptr, nullptr);

    sprintf(pSource->szLandscape, "%s/landscape/%s_landscapeinfo.json", pSource->szDir, pSource->szMapName);
}