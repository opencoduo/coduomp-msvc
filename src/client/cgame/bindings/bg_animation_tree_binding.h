#ifndef CGAME_BG_ANIMATION_TREE_BINDING_H
#define CGAME_BG_ANIMATION_TREE_BINDING_H

#include "client/cgame/client_recovered.h"

/* NOT_FROM_ORIGINAL_SOURCE: supplies cgame-owned dependency declarations to
 * the shared original BG animation-tree lookup bodies. */

/* Retail cgame keeps one copy of each name: "root" 0x3007285c (BG_FindAnims,
 * BG_FinalizePlayerAnims, CG_GetMG42Anims, CG_RegisterWeapon),
 * "MG42" 0x30072b30 (also the animation script table entry .data 0x30082200),
 * "tag_origin" 0x30071588. The shared BG units name the cgame objects; the
 * game binding leaves them as literals. */
#define bg_rootAnimationName "root"
#define bg_mg42WeaponName "MG42"
#define cg_originTagName "tag_origin"
#define BG_ROOT_ANIMATION_NAME bg_rootAnimationName
#define BG_MG42_WEAPON_NAME bg_mg42WeaponName
#define BG_ORIGIN_TAG_NAME cg_originTagName

#endif
