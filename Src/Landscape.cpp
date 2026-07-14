#include <filesystem>
#include <format>

#include "rapidjson/include/rapidjson/document.h"

#include "LFileReader.h"
#include "ILandscape.h"
#include "Material.h"

// Use stb_image for PNG loading of blend maps
#include "tinygltf/stb_image.h"

void _LoadLandscapeRegion(LANDSCAPE_REGION& region, const char* filename)
{
    rapidjson::Document JsonDocument;
    LFileReader::ReadJson(filename, JsonDocument);

    {
        auto MaterialArray = JsonDocument["MaterialID"].GetArray();
        region.nMaterial = MaterialArray.Size();
        region.pMaterialIDs = new int[region.nMaterial];

        for (int i = 0; i < region.nMaterial; i++)
            region.pMaterialIDs[i] = MaterialArray[i].GetUint64();
    }
}

void _LoadLandscapeHeight(LANDSCAPE_REGION& region, const char* filename)
{
    BYTE* pHeightData = nullptr;
    size_t nSize = 0;

    LFileReader::Read(filename, &pHeightData, &nSize);
    region.nHeightData = sqrt(nSize / sizeof(float));

    region.pHeightData = new float[region.nHeightData * region.nHeightData];
    memcpy(region.pHeightData, pHeightData, region.nHeightData * region.nHeightData * sizeof(float));
}

void _LoadLandscapeBlendMaps(LANDSCAPE_REGION& region, const char* szDir, const char* szMapName, int row, int col)
{
    // Each region has nMaterial blend layers (one PNG per material layer)
    // File format: {mapname}_{row:03d}_{col:03d}_{layerIdx:03d}.png
    region.nBlendLayers = region.nMaterial;
    region.pBlendLayers = new LANDSCAPE_BLEND_LAYER[region.nBlendLayers];

    for (int i = 0; i < region.nBlendLayers; i++)
    {
        auto& layer = region.pBlendLayers[i];
        layer.nMaterialIndex = i;

        char szFileName[MAX_PATH];
        sprintf(szFileName, "%s/landscape/blendmap/%s_%03d_%03d_%03d.png", szDir, szMapName, row, col, i);

        // Load file data via LFileReader (handles UTF-8 paths correctly)
        BYTE* pFileData = nullptr;
        size_t nFileSize = 0;
        LFileReader::Read(szFileName, &pFileData, &nFileSize);

        int width = 0, height = 0, channels = 0;
        unsigned char* data = nullptr;
        if (pFileData && nFileSize > 0)
        {
            data = stbi_load_from_memory(pFileData, (int)nFileSize, &width, &height, &channels, 1);
            delete[] pFileData;
        }

        if (data && width > 0 && height > 0)
        {
            layer.nWidth = width;
            layer.nHeight = height;
            layer.pWeightData = new BYTE[width * height];
            memcpy(layer.pWeightData, data, width * height);
            stbi_image_free(data);
        }
        else
        {
            // If blend map doesn't exist, create default (first layer = 255, rest = 0)
            layer.nWidth = 0;
            layer.nHeight = 0;
            layer.pWeightData = nullptr;
        }
    }
}

void _LoadLandscapeMaterial(LANDSCAPE_SOURCE* pSource, const char* szFileName)
{
    rapidjson::Document JsonDocument;
    LFileReader::ReadJson(szFileName, JsonDocument);

    const auto& Materials = JsonDocument["Materials"];
    if (Materials.IsArray())
    {
        pSource->nMaterialCount = Materials.Size();
        pSource->pMaterials = new LANDSCAPE_MATERIAL[pSource->nMaterialCount];

        for (int i = 0; i < pSource->nMaterialCount; i++)
        {
            const auto& LODs = Materials[i]["LOD"];
            auto& material = pSource->pMaterials[i];

            material.nLODCount = LODs.Size();
            pSource->pMaterials[i].pLOD = new MATERIAL_SOURCE[material.nLODCount];

            for (int j = 0; j < material.nLODCount; j++)
            {
                _LoadMaterial(LODs[j], material.pLOD[j]);
            }
        }
    }
}

void _LoadLandscapeInfo(LANDSCAPE_SOURCE* pSource, const char* szFileName)
{
    rapidjson::Document JsonDocument;
    LFileReader::ReadJson(szFileName, JsonDocument);

    RapidJsonGet(pSource->RegionTableSize.x, JsonDocument, "RegionTableSize.x");
    RapidJsonGet(pSource->RegionTableSize.y, JsonDocument, "RegionTableSize.y");

    RapidJsonGet(pSource->RegionSize, JsonDocument, "RegionSize", 512);
    RapidJsonGet(pSource->LeafNodeSize, JsonDocument, "LeafNodeSize", 64);

    RapidJsonGet(pSource->WorldOrigin.x, JsonDocument, "WorldOrigin.x", 0.f);
    RapidJsonGet(pSource->WorldOrigin.y, JsonDocument, "WorldOrigin.y", 0.f);

    RapidJsonGet(pSource->UnitScale.x, JsonDocument, "UnitScale.x", 100.f);
    RapidJsonGet(pSource->UnitScale.y, JsonDocument, "UnitScale.y", 100.f);

    RapidJsonGet(pSource->HeightfieldMaximum, JsonDocument, "HeightfieldMaximum", 80000.f);
    RapidJsonGet(pSource->HeightfieldMinimum, JsonDocument, "HeightfieldMinimum", -20000.f);
}

void LoadLandscape(LANDSCAPE_DESC* pDesc, LANDSCAPE_SOURCE* pSource)
{
    char szFileName[MAX_PATH];

    sprintf(szFileName, "%s/landscape/%s_landscapeinfo.json", pDesc->szDir, pDesc->szMapName);
    _LoadLandscapeInfo(pSource, szFileName);

    sprintf(szFileName, "%s/landscape/%s_materials.json", pDesc->szDir, pDesc->szMapName);
    _LoadLandscapeMaterial(pSource, szFileName);

    pSource->pRegionTable = new LANDSCAPE_REGION[pSource->RegionTableSize.x * pSource->RegionTableSize.y];

    for (int i = 0; i < pSource->RegionTableSize.x; i++)
    {
        for (int j = 0; j < pSource->RegionTableSize.y; j++)
        {
            auto& region = pSource->pRegionTable[i * pSource->RegionTableSize.y + j];

            sprintf(szFileName, "%s/landscape/regioninfo/%s_%03d_%03d.json", pDesc->szDir, pDesc->szMapName, i, j);
            _LoadLandscapeRegion(region, szFileName);

            sprintf(szFileName, "%s/landscape/heightmap/%s_%03d_%03d.r32", pDesc->szDir, pDesc->szMapName, i, j);
            _LoadLandscapeHeight(region, szFileName);

            // Load blend weight maps
            _LoadLandscapeBlendMaps(region, pDesc->szDir, pDesc->szMapName, i, j);
        }
    }
}
