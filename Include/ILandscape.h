#pragma once

#include "LInterface.h"
#include "LAssert.h"

#include <d3d11.h>
#include <DirectXMath.h>

#include "IMaterial.h"

using namespace DirectX;

struct LANDSCAPE_DESC
{
    const char* szDir{};
    const char* szMapName{};
};

// Blend weight data for one material layer in a region
struct LANDSCAPE_BLEND_LAYER
{
    int         nMaterialIndex{};   // index into region's pMaterialIDs
    int         nWidth{};           // blend map width
    int         nHeight{};          // blend map height
    BYTE*       pWeightData{};      // R8 blend weight per pixel

    ~LANDSCAPE_BLEND_LAYER() {
        delete[] pWeightData;
    }
};

struct LANDSCAPE_REGION
{
    int nMaterial{};
    int* pMaterialIDs{};

    int nHeightData{};
    float* pHeightData{};

    // Blend weights
    int nBlendLayers{};
    LANDSCAPE_BLEND_LAYER* pBlendLayers{};

    ~LANDSCAPE_REGION() {
        delete[] pMaterialIDs;
        delete[] pHeightData;
        delete[] pBlendLayers;
    }
};

struct LANDSCAPE_MATERIAL
{
    int nLODCount{};
    MATERIAL_SOURCE* pLOD{}; // every LOD has a material

    ~LANDSCAPE_MATERIAL() {
        delete[] pLOD;
    }
};

struct LANDSCAPE_SOURCE
{
    UINT        RegionSize{};
    UINT        LeafNodeSize{};
    XMFLOAT2    WorldOrigin{};
    XMFLOAT2    UnitScale{};

    XMUINT2     RegionTableSize{};

    float       HeightfieldMaximum{ 80000.f };
    float       HeightfieldMinimum{ -20000.f };

    int nMaterialCount{};

    LANDSCAPE_MATERIAL* pMaterials{};
    LANDSCAPE_REGION* pRegionTable{};

    virtual ~LANDSCAPE_SOURCE() {
        delete[] pRegionTable;
        delete[] pMaterials;
    }
};

L3DENGINE_API void LoadLandscape(LANDSCAPE_DESC* pDesc, LANDSCAPE_SOURCE* pSource);