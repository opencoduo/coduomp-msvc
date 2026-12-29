// Source: uo_cgame_mp_x86.dll 0x300303a0..0x30030c5a
//
// CG_DrawCursorhint — the "draw" half of the animated on-screen usable-entity /
// crosshair hint overlay (pick-up ammo/weapon/health, swap weapons, LMG mount,
// generic activate/use). Its seed/latch half is CG_CheckForCursorHints
// (0x3001a5b0), whose only caller is this drawer (call at 0x300303db); that
// routine copies cg.snap source fields into the persistent overlay block
// (cg.usableHintKind/ColorByte/CommandIndex + the CG_FadeColor timing pair) and
// this function immediately consumes them.
// The body touches NO pmove/footstep state; it resolves localized hint
// strings ("CGAME_PICKUPAMMO"/"CGAME_PICKUPNEWWEAPON"/"CGAME_SWAPWEAPONS"/
// "CGAME_PICKUPHEALTH"/"GMI_CGAME_LMGMOUNTPOINT"/"Hint String", ...) and the key
// bound to "+activate"/"toggle cl_run"/"+speed", fades a HUD color via CG_FadeColor, and draws
// hint text + an optional weapon icon and bar. The Mac cgame symbol
// CG_DrawCursorhint shares 11 direct named callees with this body; every
// translation goes through the Mac's CG_SafeTranslateString wrapper (0x3002d7f0,
// inlined), whose call shape sets retail's frame and registers. Behavior
// and the cross-architecture call fingerprint therefore resolve the source name.
//
// REGISTER ABI (proven from the sole caller at 0x300321c4): ECX = &hintRect
// (LEA ECX,[esp+0x18]); three dwords are then pushed (edx,ecx,eax) and read by
// this callee at [esp+0x830]/[esp+0x834]/[esp+0x838]; the caller cleans them (ADD
// ESP,0xc). Bare RET => cdecl caller-cleanup of the three stack args, plus the ECX
// register pointer. hintRect is a vec4 of screen coords {x,y,width,height} read as
// [EBX+0]/[EBX+4]/[EBX+8]/[EBX+0xc]. The three stack dwords are the font/scale/
// style triplet: arg0 (EBP, [entry+4]) and arg1 ([entry+8], e.g. the
// [esp+0x83c] reload at 0x30030749) feed every trap_R_Text_Width/Height call,
// and arg2 ([entry+0xc], e.g. [esp+0x858] at 0x3003076b) is passed only as the
// trailing parameter of the trap_R_Text_Paint call.

#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>
#include <math.h>

// Exact .rdata float constants (dumped from the binary, not inferred):
//   0x3007bce0 = 1.0    0x3007bce8 = 0.5     0x3007c188 = 1/150 (0.006666667)
//   0x3007bdb4 = 0.01   0x3007bda4 = 10.0    0x3007bf50 = -0.5
//   0x3007be24 = 1/255  0x3007be40 = 4.0     immediate 0x41000000 = 8.0f, 0x40000000 = 2.0f
#define HINT_PHASE_RATE   0.006666666828095913f  /* 0x3007c188 */
#define HINT_MS_TO_FRAC   0.009999999776482582f  /* 0x3007bdb4 (1/100) */
#define HINT_BYTE_TO_FRAC 0.003921568859368563f  /* 0x3007be24 (1/255) */
#define HINT_BAR_GAP      4.0f
#define HINT_BAR_HEIGHT   8.0f
/* Unit height scale. The Mac build keeps the multiply (rect->h * 1.0f, fmadds at cgame_mp.dll file offset
 * 0x3e668); MSVC folds it but keeps the double-to-float narrowing as a scheduler record (0x30030b95). */
#define HINT_HEIGHT_SCALE 1.0

// Style/animation selector cg_cursorHints.integer (0x305301ec).
enum {
    HINT_STYLE_PULSE_SUBSEC = 2,  // pulse on fractional seconds of the pickup timer
    HINT_STYLE_WOBBLE       = 3   // sine-wobble the hint alpha; suppress pulse
};

// Latched serverCursorHint (cg.usableHintKind, 0x3048ae08) dispatch values.
// Values 0..9 use the shared cursorHint_t names. Values above that base
// encode the two per-weapon pickup ranges; they are hint selectors,
// not EV_* entity-event ids.
enum {
    HINT_KIND_PICKUP_LO     = 0x0b,  // weapon-pickup range #1 low
    HINT_KIND_PICKUP_HI     = 0x8a,  // weapon-pickup range #1 high
    HINT_KIND_PICKUP2_LO    = 0x8b,  // weapon-pickup range #2 low
    HINT_KIND_PICKUP2_HI    = 0x10a, // weapon-pickup range #2 high
    HINT_KIND_WEAPON_BIAS   = 0x0a,  // pickup kind - 10 == weapon index (ADD ESI,-0xa)
    HINT_KIND_PICKUP2_BIAS  = 0x8a   // range #2: kind - 0x8a == weapon index
};

enum { HINT_CFGSTRING_BASE = 1365 }; // gameState hint slot base (index + 1365)

void CG_DrawCursorhint(rectDef_t *rect, int32_t font, float scale, int32_t textStyle)
{
    float *color;
    char *binding;
    const char *s;
    const char *tmpl;
    const char *p;
    const char *forStr;
    const char *swapFmt;
    const char *key;
    cgWeaponInfo_t *cgWeap;
    const weaponInfo_t *weap;
    qhandle_t shader;
    int weaponIndex;
    int n;
    float w;
    float h;
    float pulse;
    float half;
    float widthScale;
    float bias;
    char buf[MAX_STRING_CHARS];
    char lowered[MAX_STRING_CHARS];

    widthScale = 1.0f;
    bias = 0;
    if (!cg_cursorHints.integer) {
        return;
    }
    CG_CheckForCursorHints();

    /* 0x300303e8: one flat load from the hint shader band: selector -1 is
     * cgs.media.hudNoWeaponIcon, 0..9 the fixed hint shaders, 10.. the weapon
     * HUD and then the ammo icons (the band continues past usableHintShaders).
     * The kind is read from cg each time: retail reloads it after the
     * color[3] store (0x3003047a). */
    shader = cgs.media.usableHintShaders[cg.usableHintKind];
    if (cg.usableHintKind >= CURSOR_HINT_OFF && cg.usableHintKind <= CURSOR_HINT_NONE) {
        return;
    }
    if (!shader) {
        return;
    }

    color = CG_FadeColor(cg.overlayFadeStartTime, cg.overlayFadeDuration);
    if (!color) {
        trap_R_SetColor(NULL);
        cg.usableHintKind = CURSOR_HINT_OFF;
        return;
    }

    if (cg_cursorHints.integer == HINT_STYLE_WOBBLE) {
        color[3] = ((float)sin(cg.time * HINT_PHASE_RATE) + 1.0f) * color[3] * 0.5f;
    }
    if (cg_cursorHints.integer >= HINT_STYLE_WOBBLE) {
        pulse = half = 0;
    } else {
        if (cg_cursorHints.integer == HINT_STYLE_PULSE_SUBSEC) {
            pulse = (float)((int)cg.overlayFadeStartTime % 1000) * HINT_MS_TO_FRAC;
        } else {
            pulse = 10.0f * (((float)sin(cg.time * HINT_PHASE_RATE) + 1.0f) * 0.5f);
        }
        half = pulse * 0.5f;
    }

    if (cg.usableHintKind >= HINT_KIND_PICKUP_LO && cg.usableHintKind <= HINT_KIND_PICKUP_HI) {
        weaponIndex = cg.usableHintKind - HINT_KIND_WEAPON_BIAS;
        weap = BG_GetInfoForWeapon(weaponIndex);
        cgWeap = &cg_weapons[weaponIndex];
        if (weap->wideListIcon) {
            widthScale = 2.0f;
            bias = rect->w * -0.5f;
        }
        if (!BG_GetEmptySlotForWeapon(&cg.predictedPlayerState, weaponIndex)) {
            Controls_GetConfig();
            GetKeyBindingLocalizedString("+activate", &binding);
            if (BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon)->slot == weap->slot) {
                if (cg.predictedPlayerState.currentWeapon == weaponIndex) {
                    return;
                }
                forStr = CG_SafeTranslateString("CGAME_FOR");
                swapFmt = CG_SafeTranslateString("CGAME_SWAPWEAPONS");
                /* 0x300305ce: the inner va's two arguments are pushed after the
                 * outer call's last three and popped alone (ADD ESP,8). */
                s = va("%s %s %s %s", va(swapFmt, binding),
                       cg_weapons[cg.predictedPlayerState.currentWeapon].displayName, forStr,
                       cgWeap->displayName);
            } else {
                if (cg.predictedPlayerState.weaponSlots[weap->slot] == weaponIndex) {
                    return;
                }
                forStr = CG_SafeTranslateString("CGAME_FOR");
                swapFmt = CG_SafeTranslateString("CGAME_SWAPWEAPONS");
                s = va("%s %s %s %s", va(swapFmt, binding),
                       cg_weapons[cg.predictedPlayerState.weaponSlots[weap->slot]].displayName, forStr,
                       cgWeap->displayName);
            }
        } else {
            tmpl = CG_SafeTranslateString("CGAME_PICKUPNEWWEAPON");
            p = strstr(tmpl, "[%s]");
            if (p && *p) {
                Controls_GetConfig();
                GetKeyBindingLocalizedString("+activate", &binding);
                p++;
                n = p - tmpl;
                strncpy(buf, tmpl, n);
                buf[n] = 0;
                strcat(buf, binding);
                strcat(buf, p + 2);
            } else {
                strcpy(buf, tmpl);
            }
            s = va(buf, cgWeap->displayName);
        }
        w = trap_R_Text_Width(s, font, scale, 0);
        h = trap_R_Text_Height(font, scale);
        trap_R_Text_Paint((rect->w - w) * 0.5f + rect->x, rect->y - h, font, scale, color, s, 0, 0, textStyle);
    } else if (cg.usableHintKind >= HINT_KIND_PICKUP2_LO && cg.usableHintKind <= HINT_KIND_PICKUP2_HI) {
        weaponIndex = cg.usableHintKind - HINT_KIND_PICKUP2_BIAS;
        weap = BG_GetInfoForWeapon(weaponIndex);
        cgWeap = &cg_weapons[weaponIndex];
        tmpl = CG_SafeTranslateString("CGAME_PICKUPAMMO");
        p = strstr(tmpl, "[%s]");
        if (p && *p) {
            Controls_GetConfig();
            GetKeyBindingLocalizedString("+activate", &binding);
            p++;
            /* No named length here. Its five references (U 10 x C 6) gave
             * the length colour priority 60 over tmpl's 54, so it took ESI;
             * the unnamed CSE temporary scores 48, so tmpl takes ESI and the
             * length EDI as retail (0x300307ca, 0x30030802). */
            strncpy(buf, tmpl, p - tmpl);
            buf[p - tmpl] = 0;
            strcat(buf, binding);
            strcat(buf, p + 2);
        } else {
            strcpy(buf, tmpl);
        }
        s = va(buf, cgWeap->displayName);
        w = trap_R_Text_Width(s, font, scale, 0);
        h = trap_R_Text_Height(font, scale);
        trap_R_Text_Paint((rect->w - w) * 0.5f + rect->x, rect->y - h, font, scale, color, s, 0, 0, textStyle);
    } else if (cg.usableHintKind == CURSOR_HINT_LMG) {
        Controls_GetConfig();
        GetKeyBindingLocalizedString("toggle cl_run", &binding);
        if (!stricmp(binding, "Unbound")) {
            GetKeyBindingLocalizedString("+speed", &binding);
        }
        s = va(CG_SafeTranslateString("GMI_CGAME_LMGMOUNTPOINT"), binding);
        w = trap_R_Text_Width(s, font, scale, 0);
        h = trap_R_Text_Height(font, scale);
        trap_R_Text_Paint((rect->w - w) * 0.5f + rect->x, rect->y - h, font, scale, color, s, 0, 0, textStyle);
    } else if (cg.usableHintCommandIndex >= 0) {
        s = CG_ConfigString(cg.usableHintCommandIndex + HINT_CFGSTRING_BASE);
        if (s && *s) {
            tmpl = CG_TranslateMessage(s, "Hint String");
            /* 0x300309c0: the marker is found in a lowered copy; the key is
             * spliced into the original translated text in that buffer. The
             * translation lives in its own slot (0x300309b9) and the painted
             * text is selected at the join (0x30030aa2/0x30030aa7). */
            strcpy(lowered, tmpl);
            Q_strlwr(lowered);
            p = strstr(lowered, "[%s]");
            if (p) {
                n = p - lowered;
                strncpy(lowered, tmpl, n + 1);
                lowered[n + 1] = 0;
                n += 3;
                Controls_GetConfig();
                if (!GetKeyBindingLocalizedString("+activate", &binding)) {
                    key = CG_SafeTranslateString("KEY_USE");
                } else {
                    key = binding;
                }
                strcat(lowered, key);
                strcat(lowered, tmpl + n);
                s = lowered;
            } else {
                s = tmpl;
            }
            w = trap_R_Text_Width(s, font, scale, 0);
            h = trap_R_Text_Height(font, scale);
            trap_R_Text_Paint((rect->w - w) * 0.5f + rect->x, rect->y - h, font, scale, color, s, 0, 0, textStyle);
        }
    } else if (cg.usableHintKind == CURSOR_HINT_HEALTH) {
        Controls_GetConfig();
        GetKeyBindingLocalizedString("+activate", &binding);
        s = va(CG_SafeTranslateString("CGAME_PICKUPHEALTH"), binding);
        w = trap_R_Text_Width(s, font, scale, 0);
        h = trap_R_Text_Height(font, scale);
        trap_R_Text_Paint((rect->w - w) * 0.5f + rect->x, rect->y - h, font, scale, color, s, 0, 0, textStyle);
    }

    trap_R_SetColor(color);
    CG_DrawPic(rect->x - half + bias, rect->y - half, widthScale * rect->w + pulse, (float)(rect->h * HINT_HEIGHT_SCALE) + pulse, shader);
    trap_R_SetColor(NULL);

    /* 0x30030bed: the progress bar colour is written through the fade colour. */
    if (cg.usableHintColorByte) {
        color[0] = 0;
        color[1] = 0;
        color[2] = 1.0f;
        color[3] = 0.5f;
        CG_FilledBar(rect->x, rect->h + rect->y + HINT_BAR_GAP, rect->w, HINT_BAR_HEIGHT, color, NULL, NULL,
                     cg.usableHintColorByte * HINT_BYTE_TO_FRAC, 0);
    }
}
