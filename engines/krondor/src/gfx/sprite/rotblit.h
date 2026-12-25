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

#ifndef BAK_ROTBLIT_H
#define BAK_ROTBLIT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void *g_pRotBlitDispatchFp;
extern short g_anRotBlitVertX[4];
extern short g_anRotBlitVertY[4];
extern unsigned short g_wRotBlitIdxTop;
extern unsigned short g_wRotBlitIdxBottom;
extern unsigned short g_wRotBlitIdxNextCW;
extern unsigned short g_wRotBlitIdxOppCW;
extern void *g_pRotBlitStep1Fp;
extern void *g_apRotBlitStep1FpTable[4];
extern void *g_pRotBlitStep2Fp;
extern void *g_apRotBlitStep2FpTable[4];
extern void *g_pRotBlitStep3Fp;
extern void *g_apRotBlitStep3FpTable[4];
extern void *g_pRotBlitStep4Fp;
extern void *g_apRotBlitStep4FpTable[4];
extern short g_aStretchYSrcTable[400];
extern short g_aStretchXSrcTable[640];

extern void stretch_walk_x_clipped(int *out_xs, int x_start, int count, int x_step, int span);
extern void vga_reset_gc_default_thunk(void);
extern void jmp_via_2f48(unsigned char *sprite, int x, int y, int angle, int dx, int dy, int flag1,
						 int flag2);
extern void read_4words_from_2tables(unsigned short *a, unsigned short *b, unsigned short *c, unsigned short *d);

} // namespace Src
} // namespace Krondor

#endif
