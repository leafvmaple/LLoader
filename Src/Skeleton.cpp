#include "Skeleton.h"

#include <cstdio>
#include <iostream>
#include <unordered_map>

bool LoadSkeleton(const SKELETON_DESC* pDesc, SKELETON_SOURCE* pSource) {
    char szLine[MAX_PATH];
    std::vector<std::vector<std::string>> childBoneNames;
    std::unordered_map<std::string, int> boneMap;
    
    FILE* f = fopen(pDesc->szName, "r");
    if (!f) {
        std::cerr << "[Skeleton] ERROR: Cannot open file: " << pDesc->szName << std::endl;
        return false;
    }

    if (fscanf(f, "%d\n", &pSource->nBoneCount) != 1) {
        std::cerr << "[Skeleton] ERROR: Failed to read bone count from: " << pDesc->szName << std::endl;
        fclose(f);
        return false;
    }
    
    std::cout << "[Skeleton] Loading " << pSource->nBoneCount << " bones from: " << pDesc->szName << std::endl;

    pSource->pBones = new SKELETON_BONE_SOURCE[pSource->nBoneCount];
    childBoneNames.resize(pSource->nBoneCount);

    for (int i = 0; i < pSource->nBoneCount; i++) {
        fgets(szLine, MAX_PATH, f);
        szLine[strlen(szLine) - 1] = '\0';
        for (int j = 0; szLine[j]; j++)
            szLine[j] = tolower(szLine[j]);

        _LineToBoneInfo(szLine, childBoneNames[i]);

        boneMap[childBoneNames[i][0]] = i;
    }

    for (int i = 0; i < pSource->nBoneCount; i++) {
        auto& bone = pSource->pBones[i];

        strcpy(bone.szBoneName, childBoneNames[i][0].c_str());

        bone.nChildCount = childBoneNames[i].size() - 1;
        bone.pChildren = new int[bone.nChildCount];

        for (int j = 0; j < bone.nChildCount; j++) {
            int childBoneIndex = boneMap[childBoneNames[i][j + 1]];
            bone.pChildren[j] = childBoneIndex;
            pSource->pBones[childBoneIndex].nParentIndex = i;
        }
    }

    if (fscanf(f, "%d\n", &pSource->nRootBoneCount) != 1) {
        std::cerr << "[Skeleton] WARNING: Failed to read root bone count, defaulting to 1" << std::endl;
        pSource->nRootBoneCount = 1;
        pSource->pRootBoneIndies = new int[1];
        pSource->pRootBoneIndies[0] = 0;
    } else {
        pSource->pRootBoneIndies = new int[pSource->nRootBoneCount];
        for (int i = 0; i < pSource->nRootBoneCount; i++) {
            if (fscanf(f, "%d\n", &pSource->pRootBoneIndies[i]) != 1) {
                pSource->pRootBoneIndies[i] = 0;
            }
        }
    }
    
    fclose(f);
    return true;
}

void _LineToBoneInfo(const char szLineBuffer[], std::vector<std::string>& childBoneNames) {
    char* szFind = nullptr;
    char* szLine = nullptr;
    bool bFirst = false;

    szLine = (char*)szLineBuffer;
    while (szFind = strstr(szLine, "  "))
    {
        *szFind = '\0';
        childBoneNames.push_back(szLine);
        szLine = szFind + 2;
    }
    childBoneNames.push_back(szLine);
}