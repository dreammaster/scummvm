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

#ifndef BAK_PROJECT_H
#define BAK_PROJECT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void project_perspective_xy(int x, int depth, int y, int *out_vec3);
extern void project_world_to_screen(int x, int y, int z, int *out_screen_xy, ViewContext *widget);
extern void project_tile_to_screen(int tile_x, int tile_y, int *out_screen);
extern void project_cursor_to_world_tile(long *out_world_xyz);

} // namespace Src
} // namespace Krondor

#endif
