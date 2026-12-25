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

#ifndef BAK_FMAP_H
#define BAK_FMAP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern ImageRecord **g_pFmapIconTable;
extern unsigned short *g_pFmapTownXCoords;
extern unsigned short *g_pFmapTownYCoords;
extern unsigned short *g_pFmapTownLabels;
extern unsigned short g_wFmapMapWidth;
extern unsigned short g_wFmapMapHeight;
extern unsigned short g_wFmapHotspotW;
extern unsigned short g_wFmapHotspotH;
extern unsigned short g_wFmapTownCount;
extern unsigned short g_wFmapLabelRectW;
extern unsigned short g_wFmapLabelRectH;
extern unsigned char *g_pFmapLabelRectBuf;

extern void fmap_screen_run(void);
extern void fmap_twn_load(void);
extern void fmap_hotspots_unload(void);
extern int fmap_hit_test_cursor(void);
extern int fmap_xy_lookup_for_chapter(int *out_x, int *out_y);
extern int fmap_farptr_normalize(unsigned int *pHeading);

} // namespace Src
} // namespace Krondor

#endif
