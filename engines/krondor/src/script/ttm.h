/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef BAK_TTM_H
#define BAK_TTM_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nPaletteCycleSavedDuration;
extern short g_nScriptTickOverride;
extern short g_nScriptSubOriginX;
extern short g_nScriptSubOriginY;
extern unsigned short g_wTtmBlitTint;
extern unsigned short g_nScriptCurOpcode;
extern unsigned short g_wScriptOpCursorCache;
extern short g_aPaletteCycleBandEnd[3];
extern short g_aPaletteCycleBandStart[3];
extern unsigned short g_wScript537fbOpVestigial;
extern unsigned short g_aTtmResourceSlots[20];
extern char g_szTtmScratch[100];
extern unsigned char *g_pPendingPalette;

extern int ttmscript_interpret_loop(int block_index);
extern int ttmscript_find_block_by_tag(int tag_arg);
extern char *ttmscript_strcpy_to_scratch(int param_1, char *param_2);
extern ScriptObject *ttmscript_body_after_args(void);
extern void ttmscript_vport_set_large_enough(int x, int y, int w, int h);
extern void ttmscript_pal_cycle_band_add(int param_1, int param_2);
extern void ttmscript_screen_trans_disp(unsigned short param_1, unsigned short param_2, int param_3, int param_4,
										unsigned short param_5, unsigned short param_6);
extern unsigned short ttmscript_lookup_coord_global(unsigned short idx);
extern void ttmscript_vports_reset_all_100(void);
extern void ttmscript_sfx_channels_stop_all(void);

} // namespace Src
} // namespace Krondor

#endif
