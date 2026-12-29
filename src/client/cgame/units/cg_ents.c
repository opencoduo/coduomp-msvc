/* Retail cgame cg_ents translation unit: the module units in retail address order. */
#include "client/cgame/render/cg_setupweaponlightingorigin.c"
#include "client/cgame/entities/general_entity.c"
#include "client/cgame/render/cg_flareinviewcone.c"
#include "client/cgame/entities/item_entity.c"
#include "client/cgame/entities/entity_effects.c"
#include "client/cgame/animation/cg_createmg42weaponanimtree.c"
#include "client/cgame/animation/cg_mg42_docontrollers.c"
#include "client/cgame/entities/turret_entity.c"
#include "client/cgame/entities/cg_missile.c"
#include "client/cgame/entities/cg_mover.c"
#include "client/cgame/entities/cg_scriptmover.c"
#pragma optimize("p", on)
#include "client/cgame/entities/cg_addlightningbeam.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "client/cgame/entities/cg_portal.c"
#pragma optimize("", on)
#include "client/cgame/entities/cg_adjustpositionformover.c"
#include "client/cgame/functions/cg_addcentityifvalid.c"
#include "client/cgame/entities/cg_setframeinterpolation.c"
#include "client/cgame/entities/cg_setgunhandfromnotetracks.c"
#pragma optimize("p", on)
#include "client/cgame/entities/cg_addpacketentities.c"
#pragma optimize("", on)
#include "client/cgame/functions/cg_dobjupdateinfo.c"
#include "client/cgame/animation/cg_dobjsetlocaltaginternal.c"
#include "client/cgame/animation/cg_dobjsetlocaltag.c"
#include "client/cgame/animation/cg_dobjsetcontroltagangles.c"
#include "client/cgame/animation/cg_dobjgetentitybonematrix.c"
#include "client/cgame/animation/cg_dobjgetworldtagmatrix.c"
#include "client/cgame/animation/cg_dobjgetspecialtagworldmatrix.c"
#include "client/cgame/functions/recovered_math_transform_leaves.c"
#include "client/cgame/animation/cg_dobjgetboneboundswireframe.c"
#include "client/cgame/animation/cg_dobjgetworldboneboundswireframe.c"
/* Source: uo_cgame_mp_x86.dll 0x300851ac..0x300851c4 (.data), six pointers.
 * Raw pointer order (objdump): 0x30077278, 0x30077260, 0x3007724c,
 * 0x30077234, 0x3007721c, 0x30077204. CG_Vehicle_DoControllers walks exactly
 * these six cells and passes each pointed-to string directly to trap 0xb2. */
const char *cg_vehicleWheelTags[6] = {
    "tag_wheel_front_left",
    "tag_wheel_front_right",
    "tag_wheel_back_left",
    "tag_wheel_back_right",
    "tag_wheel_middle_left",
    "tag_wheel_middle_right",
};
#pragma optimize("p", on)
#include "client/cgame/vehicles/cg_vehicle_docontrollers.c"
#pragma optimize("", on)
#include "client/cgame/vehicles/cg_addhudheadiconsprite.c"
#include "client/cgame/vehicles/cg_vehicleownericon.c"
#include "client/cgame/vehicles/cg_addcentity_vehicle.c"
#include "client/cgame/entities/looped_sound_entity.c"
#include "client/cgame/entities/cg_addcentity_loopedfx.c"
#include "client/cgame/animation/cg_interpolateentityposition.c"
#include "client/cgame/animation/cg_calcentitylerppositions.c"
#include "client/cgame/functions/cg_createturretanimtree.c"
#include "client/cgame/animation/cg_refreshentitydobjanimtree.c"
#include "client/cgame/animation/cg_player_docontrollers.c"
#include "client/cgame/animation/cg_docontrollers.c"
#include "client/cgame/animation/cg_dobjcalcpose.c"
#include "client/cgame/animation/cg_dobjcalcbone.c"
#include "client/cgame/animation/cg_dobjcalcbonegeneric.c"
#include "client/cgame/entities/add_centity.c"
