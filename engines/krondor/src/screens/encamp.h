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

#ifndef BAK_ENCAMP_H
#define BAK_ENCAMP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short *g_pEncampBmpAssetTable;
extern unsigned short *g_pEncampHotspotX;
extern unsigned short *g_pEncampHotspotY;
extern unsigned short *g_pClockHandVertsX;
extern unsigned short *g_pClockHandVertsY;
extern unsigned char *g_pEncampPaletteRemapLut;
extern char *g_apszEncampStatColHeaders[2];
extern char *g_pszHpSeparator;
extern unsigned short g_anEncampStatColX[2];
extern unsigned short g_wEncampHotspotSubW;
extern unsigned short g_wEncampHotspotSubH;
extern unsigned short g_wEncampHotspotBoxW;
extern unsigned short g_wEncampHotspotBoxH;
extern unsigned short g_wEncampHotspotCount;
extern unsigned short g_wEncampClockVertexCount;

extern void encamp_run(void);
extern void encamp_load(void);
extern void encamp_teardown(void);
extern void encamp_restore_screen_background(void);
extern void encamp_proj_trail_emit_facing(int a, int b, int c, unsigned int d, unsigned int e, unsigned int f);
extern int encamp_hotspot_at_cursor(void);
extern void encamp_build_palette_remap_lut(void);
extern void encamp_free_buffer(void);
extern unsigned int encamp_palette_nearest_color(unsigned char *palette_ptr, int bias);
extern void encamp_draw_clock_hand(unsigned int time_in_period);
extern void encamp_draw_party_stats(void);

} // namespace Src
} // namespace Krondor

#endif
