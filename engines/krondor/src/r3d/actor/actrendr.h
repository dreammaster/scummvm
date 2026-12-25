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

#ifndef BAK_ACTRENDR_H
#define BAK_ACTRENDR_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern char actorrender_frustum_cull(void);
extern int actorrender_mesh_parts_cull_sort(int part_off, int part_count, int *parts);
extern int actorrender_mesh_part_ptr_arr(int extra, int count, int base, int *output);
extern void actorrender_mesh_parts(int part_off, int part_count, int *part_ptr_array);
extern void actorrender_entity(WorldObject *entry);

} // namespace Src
} // namespace Krondor

#endif
