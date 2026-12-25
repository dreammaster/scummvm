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

#ifndef BAK_PALDRV_H
#define BAK_PALDRV_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern short g_palette_cycle_count;
extern short g_nPaletteScaledIntensity;
extern short g_nPaletteScaledLevel;
extern int g_nCurChunkSize;
extern unsigned short g_awPaletteSizeByAdapter[16];
extern char g_szPalVgaChunkTag[9];
extern char g_szPalEgaChunkTag[9];
extern char g_szPalCgaChunkTag[9];
extern char g_szPalEmptyChunkTag[1];
extern unsigned short g_apszPalChunkTagByAdapter[16];
extern unsigned char *g_pCurPalette;
extern short g_palette_cycle_end[10];
extern short g_palette_cycle_start[10];
extern short g_palette_cycle_target[10];

extern unsigned char *chunk_load_into_slot(FileRef *file);
extern unsigned char *palette_set_active(unsigned char *palette);
extern void cache_release(unsigned char *buf_farptr);
extern void palette_set_scaled(unsigned int first_color, unsigned int last_color, int target_color, int intensity);
extern int palette_cycle_add(int start, int count, int target);
extern void palette_cycle_tick(void);
extern void memcpy_inline(unsigned char *src, unsigned char *dst, int count);

} // namespace Src
} // namespace Krondor

#endif
