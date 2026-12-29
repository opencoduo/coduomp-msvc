/* BG_WeaponAmmo: retail-order piece of bg_weapon_files.c, included by
 * units/bg_weapons.c after bg_weapon_ammo_registry.c. */

int BG_WeaponAmmo(gclient_t *client, int weapon)
{
    int ammoIndex = BG_AmmoForWeapon(weapon);
    int clipIndex = BG_ClipForWeapon(weapon);

    return client->ps.ammo[ammoIndex] + client->ps.clips[clipIndex];
}
