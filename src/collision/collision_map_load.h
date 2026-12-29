#ifndef CODUO_COLLISION_MAP_LOAD_H
#define CODUO_COLLISION_MAP_LOAD_H

#include "qcommon/bsp_types.h"
#include "qcommon/collision_map_types.h"
#include "qcommon/qcommon_runtime_types.h"
#include "qcommon/server_runtime_types.h"
#include "reference_static_assert.h"

#include <stddef.h>

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Complete collision-map loader state shared by the Windows client/listen
 * server and Linux dedicated engine.  The Windows addresses document the
 * original storage identity retained by the recovered client. */
/* Original clipMap_t: one 0xa15c-byte object at 0x0494ddc0, cleared by the
 * single Com_Memset in CM_LoadMap 0x0041d245 and followed by cmod_base. */
typedef struct clipMap_s {
    char name[MAX_QPATH];                       /* +0x0000 */
    int32_t numStaticModels;                    /* +0x0040 */
    worldSectorAreaLink_t *staticModelList;     /* +0x0044 */
    int32_t numMaterials;                       /* +0x0048 */
    dshader_t *materials;                       /* +0x004c */
    int32_t numBrushSides;                      /* +0x0050 */
    collisionBrushSide_t *brushsides;           /* +0x0054 */
    int32_t numPlanes;                          /* +0x0058 */
    cplane_t *planes;                           /* +0x005c */
    int32_t numNodes;                           /* +0x0060 */
    collisionNode_t *nodes;                     /* +0x0064 */
    int32_t numLeafs;                           /* +0x0068 */
    collisionLeaf_t *leafs;                     /* +0x006c */
    int32_t numLeafBrushes;                     /* +0x0070 */
    int32_t *leafbrushes;                       /* +0x0074 */
    int32_t numLeafSurfaces;                    /* +0x0078 */
    int32_t *leafsurfaces;                      /* +0x007c */
    int32_t numSubModels;                       /* +0x0080 */
    collisionModel_t *cmodels;                  /* +0x0084 */
    int32_t numBrushes;                         /* +0x0088 */
    collisionBrush_t *brushes;                  /* +0x008c */
    int32_t numClusters;                        /* +0x0090 */
    int32_t clusterBytes;                       /* +0x0094 */
    uint8_t *visibility;                        /* +0x0098 */
    qboolean vised;                             /* +0x009c */
    int32_t numEntityChars;                     /* +0x00a0 */
    char *entityString;                         /* +0x00a4 */
    int32_t numAreas;                           /* +0x00a8 */
    collisionArea_t *areas;                     /* +0x00ac */
    int32_t *areaPortals;                       /* +0x00b0 */
    int32_t numTerrainPatches;                  /* +0x00b4 */
    collisionTerrainPatch_t *terrainPatches;    /* +0x00b8 */
    int32_t floodvalid;                         /* +0x00bc */
    int32_t checkcount;                         /* +0x00c0 */
    vec3_t worldMins;                           /* +0x00c4 */
    vec3_t worldMaxs;                           /* +0x00d0 */
    collisionBrush_t *box_brush;                /* +0x00dc */
    collisionModel_t box_model;                 /* +0x00e0 */
    worldSector_t worldSectorRoot;              /* +0x0108 */
    worldSector_t *freeWorldSectors;            /* +0x0130 */
    worldSector_t nullWorldSector;              /* +0x0134 */
    worldSector_t worldSectors[SERVER_WORLD_SECTOR_POOL_COUNT]; /* +0x015c */
} clipMap_t;

REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load_h, __LINE__, offsetof(clipMap_t, box_model) == 0xe0,
               "i386 clipMap_t box model offset changed");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load_h, __LINE__, offsetof(clipMap_t, worldSectorRoot) == 0x108,
               "i386 clipMap_t world-sector root offset changed");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load_h, __LINE__, offsetof(clipMap_t, worldSectors) == 0x15c,
               "i386 clipMap_t world-sector pool offset changed");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load_h, __LINE__, sizeof(clipMap_t) == 0xa15c,
               "i386 clipMap_t size changed");

extern clipMap_t cm;                                /* CoDUOMP 0x0494ddc0 */
extern uint8_t *cmod_base;                       /* CoDUOMP 0x04957f1c */
extern cvar_t *cm_noCurves;                         /* CoDUOMP 0x0494ddbc */
extern cvar_t *cm_playerCurveClip;                  /* CoDUOMP 0x04957f20 */

void CMod_LoadShaders(const lump_t *lump);
void CMod_LoadNodes(const lump_t *lump);
void CMod_LoadSubmodels(const lump_t *lump);
void CMod_LoadBrushes(const lump_t *brushLump,
                      const lump_t *brushSideLump);
void CMod_LoadLeafs(const lump_t *lump);
void CMod_LoadPlanes(const lump_t *lump);
void CMod_LoadLeafBrushes(const lump_t *lump);
void CMod_LoadLeafSurfaces(const lump_t *lump);
void CMod_LoadLeafCurvesAndTerrain(const lump_t *patchLump,
                                   const lump_t *vertexLump,
                                   const lump_t *indexLump);
void CMod_LoadEntityString(const lump_t *lump);
void CMod_LoadVisibility(const lump_t *lump);
void CM_LoadMap(const char *mapName, qboolean clientLoad,
                int32_t *checksum);
void CM_SaveLump(int32_t lumpIndex, const void *replacementData,
                 int32_t replacementLength, int32_t *checksum);
int32_t CM_LoadMapLump(int32_t lumpIndex, void **buffer);
void CM_FreeMapLump(void *buffer);

#ifdef __cplusplus
}
#endif

#endif
