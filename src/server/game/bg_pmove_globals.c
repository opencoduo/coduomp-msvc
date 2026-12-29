/*
 * bg_pmove.c state and movement cvars. Retail game places them in the
 * COMMON group between the bg_weapons and bg_misc units. Included by the
 * bg_pmove unit (a C unit; to the next C unit,
 * bg_slidemove, defined them while bg_pmove was /TP).
 */
#include "game_globals.h"

pmove_t *pm;
pml_t pml;
vmCvar_t bg_viewheight_standing;
vmCvar_t bg_viewheight_crouched;
vmCvar_t bg_viewheight_prone;
vmCvar_t bg_ladder_yawcap;
vmCvar_t bg_prone_yawcap;
vmCvar_t bg_lmg_yawcap;
vmCvar_t bg_nofatigue;
vmCvar_t bg_foliagesnd_minspeed;
vmCvar_t bg_foliagesnd_maxspeed;
vmCvar_t bg_foliagesnd_slowinterval;
vmCvar_t bg_foliagesnd_fastinterval;
vmCvar_t bg_foliagesnd_resetinterval;
vmCvar_t bg_fallDamageMinHeight;
vmCvar_t bg_fallDamageMaxHeight;
