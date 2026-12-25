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

#ifndef BAK_CIRCLE_H
#define BAK_CIRCLE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nCircleCenterX;
extern short g_nCircleClipCenterY;
extern short g_nCircleClipDyMax;
extern short g_nCircleClipDyMin;
extern short g_nCircleClipTopY;
extern unsigned short *g_pSpanBufCursor;
extern CirclePlotterFn *g_pfnCirclePlotter;

extern void draw_circle(int radius, int cx, int cy);
extern unsigned long draw_circle_bresenham(int radius, int cx, int cy);
extern void record_circle_span(int dx, int dy);
extern void circle_plot_mirror_pair(int dx, int dy);

} // namespace Src
} // namespace Krondor

#endif
