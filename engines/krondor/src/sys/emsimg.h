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

#ifndef BAK_EMSIMG_H
#define BAK_EMSIMG_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern ImageRecord **emsimg_migrate_to_ems(ImageRecord **image_record_list);
extern int *emsimg_load_to_ems(char *fname);
extern void emsimg_free_paged(void *pImgRecord);
extern void emsimg_polygon_quad_canonicalize();
extern void emsimg_gouraud_blit_paged(unsigned int *page_ptr, int *xs, int *ys);
extern void emsimg_sprite_blit_scaled_paged(ImageRecord *sprite, int dst_x, int dst_y, unsigned int frame,
											int width, int height);
extern void emsimg_putsprite_ems_swap(unsigned int *img_ptr, int x, int y);
extern void emsimg_map_then_call_180c(unsigned int *p_id_or_ptr, int x, int y, unsigned int flip_flags);

} // namespace Src
} // namespace Krondor

#endif
