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

#ifndef BAK_WORLDRND_H
#define BAK_WORLDRND_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_spriteBankCount;
extern PagedArrayEntry *g_spriteBanks;
extern ImageRecord *g_pBillboardSpriteImg;
extern short g_nBillboardScrX;
extern short g_nBillboardScrY;
extern short g_nBillboardW;
extern short g_nBillboardH;
extern unsigned short g_nFogRemapTableCount;
extern unsigned short g_wSpriteFogBucketWidth;
extern unsigned long g_lSpriteFogOnsetDist;
extern long g_lSpriteFogFarDist;
extern unsigned short g_nLodBucketWidth;
extern unsigned long g_dwLodNearThreshold;
extern unsigned long g_lFarCullDist;

extern ImageRecord **worldrender_table_swap(int slot, ImageRecord **new_table_ptr);
extern void worldrender_swap_record_table(int slot_a, int slot_b);
extern ImageRecord **worldrender_table_load(int slot, char *fname);
extern void worldrender_table_unload(int slot);
extern ImageRecord *worldrender_paged_array_get(int index);
extern int *worldrender_mesh_vertex_to_world(unsigned char idx, int *out_vec3);
extern void worldrender_sprite_billboard(unsigned char *entry);
extern void worldrender_textured_quad_lod(int texture_index, int *xs, int *ys);
extern void worldrender_world_point_as_circ(CircObj *obj);

} // namespace Src
} // namespace Krondor

#endif
