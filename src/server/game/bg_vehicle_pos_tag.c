/* BG_GetVehiclePosTag and the bg frame clock: retail-order piece of
 * bg_player_state.c, included by units/bg_misc.c after
 * bg_prone_movement.c. */

/* ------------------------------------------------------------------ */
/*  0x23087  BG_GetVehiclePosTag                                      */
/* ------------------------------------------------------------------ */

/* Windows game RVA 0x7f40: seven local pointer initializers and an indexed load. */
const char *BG_GetVehiclePosTag(int vehiclePos)
{
    const char *vehiclePosTags[7] = {
        "*unused*",
        "tag_player",
        "tag_secondary_player",
        "tag_passenger",
        "tag_passenger2",
        "tag_passenger3",
        "tag_passenger4",
    };

    return vehiclePosTags[vehiclePos];
}

/* BG frame clock: COMMON in the bg_misc unit's group. */
bg_t bg;
