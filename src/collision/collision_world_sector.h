#ifndef CODUO_COLLISION_WORLD_SECTOR_H
#define CODUO_COLLISION_WORLD_SECTOR_H

#include "qcommon/server_runtime_types.h"
#include "collision_map_load.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Recursive-query carrier. Retail CM_AreaEntities (0x0042acf0) reserves a
 * 0x20-byte record whose first and last dwords neither CM_AreaEntities nor
 * CM_AreaEntities_r (0x0042aba0, contentsMask at +0x18) initializes or
 * reads; the unoptimized Linux caller also leaves the leading dword dead. */
typedef struct cmAreaEntitiesWork_s {
    int32_t field_00;
    const float *mins;
    const float *maxs;
    int32_t *entityList;
    int32_t count;
    int32_t maxCount;
    int32_t contentsMask;
    int32_t field_1c;
} cmAreaEntitiesWork_t;


void CM_ClearWorld(void);
worldSector_t *CM_AllocWorldSector(const vec2_t mins, const vec2_t maxs);
void CM_SortNode(worldSector_t *sector, const vec2_t sectorMins, const vec2_t sectorMaxs);
void CM_UnlinkEntity(svEntity_t *serverEntity);
void CM_LinkEntity(svEntity_t *serverEntity, const vec2_t mins, const vec2_t maxs);
qboolean CM_IsBigStaticModel(const vec3_t mins, const vec3_t maxs);
void CM_LinkStaticModel(worldSectorAreaLink_t *areaLink);
void CM_AreaEntities_r(worldSector_t *sector, cmAreaEntitiesWork_t *work);
int32_t CM_AreaEntities(const vec3_t mins, const vec3_t maxs,
                        int32_t *entityList, int32_t maxEntityCount,
                        int32_t contentsMask);

#ifdef __cplusplus
}
#endif

#endif
