/* Retail cgame cg_localents translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30530780 (.data); refs=2 width=4; first=0x3002a9e8.
 * cg_localEntities: the fixed pool of MAX_LOCAL_ENTITIES (128) localEntity_t (stride
 * 0xec == 236 bytes, spanning 0x30530780..0x30537d80). CG_InitLocalEntities (0x3002a9e0)
 * zeroes the whole pool (rep stosd 0x1d80 dwords = 30208 = 128*236) and chains the free
 * list through ->next. The mechanical export owner=anglenormalize180accurate was a size
 * guess (this is not an angle helper); it also split two interior element addresses into
 * their own symbols: 0x30530784 == &cg_localEntities[0].next (was
 * g_data_..._30530784) and 0x30537c98 == &cg_localEntities[127].next (was
 * g_data_..._30537c98). All three are fields inside this one array and are unified here. */
localEntity_t cg_localEntities[MAX_LOCAL_ENTITIES];
/* Source: uo_cgame_mp_x86.dll 0x30537d80 (.data); refs=8 width=4; first=0x3002a9fe.
 * cg_freeLocalEntities: head of the localEntity_t free list (chained via ->next).
 * CG_InitLocalEntities sets it to &cg_localEntities[0]; consumed by
 * CG_AllocLocalEntity / CG_FreeLocalEntity. (owner label was wrong.) */
struct localEntity_s *cg_freeLocalEntities;
/* Source: uo_cgame_mp_x86.dll 0x30537da0 (.data); refs=7+4 width=4; first=0x3002a9ef.
 * cg_activeLocalEntities: sentinel of the circular doubly-linked active list.
 * .prev at +0x0 (0x30537da0), .next at +0x4 (0x30537da4); CG_InitLocalEntities
 * self-links both at runtime. Unifies the mechanically-split symbols that were at
 * 0x30537da0 (was g_data_..._30537da0) and 0x30537da4 (was g_data_..._30537da4). */
localEntity_t cg_activeLocalEntities;
/* Source: uo_cgame_mp_x86.dll 0x30134cfc (.data); refs=8 width=4; first=0x3002aa24.
 * cg_numLocalEntities: number of localEntity_t on the cg_activeLocalEntities list.
 * Zeroed by CG_InitLocalEntities, ++ by CG_AllocLocalEntity, -- by CG_FreeLocalEntity.
 * (Provisional name by role; the mechanical owner="anglenormalize180accurate" is wrong.)
 */
int32_t cg_numLocalEntities = 0;
#include "client/cgame/effects/cg_initlocalentities.c"
#include "client/cgame/functions/cg_freelocalentity.c"
#include "client/cgame/effects/cg_alloclocalentity.c"
#include "client/cgame/effects/cg_addmovingtracer.c"
#include "client/cgame/effects/cg_addfadergb.c"
#include "client/cgame/effects/cg_addscalefade.c"
#include "client/cgame/effects/cg_addlocalentities.c"
