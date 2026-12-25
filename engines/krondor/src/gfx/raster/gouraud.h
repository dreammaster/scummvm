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

#ifndef BAK_GOURAUD_H
#define BAK_GOURAUD_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void gfx_gouraud_blit_quad(unsigned short *quad, int *vy_array, int *vx_array);
extern void gfx_gouraud_span_dispatch(int v0, int v1, unsigned short *quad, int *out_a, int *out_b,
									  int *out_c, int *out_d);
extern int compare_edge_slopes(int x1, int x2, int y_base, int y1, int x3, int x4);
extern void edge_step_init(long *step, int count);

} // namespace Src
} // namespace Krondor

#endif
