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

#ifndef BAK_SCROLL_H
#define BAK_SCROLL_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nVgaScrollPageCount;
extern short g_nVgaScrollPanStep;
extern unsigned char *g_pVgaScrollScratchBuf;

extern void scrolltrans_pageflip_pan(int x_off, int line, int screen_width, int set_split);
extern void scrolltrans_planar_blit_pageflip(int direction, int x_off, int y, int screen_width);
extern void scrolltrans_scroll(int direction, int duration, int distance);
extern void scrolltrans_scroll_fast(int direction, int speed, int distance);

} // namespace Src
} // namespace Krondor

#endif
