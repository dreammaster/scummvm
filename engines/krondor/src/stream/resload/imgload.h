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

#ifndef BAK_IMGLOAD_H
#define BAK_IMGLOAD_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern int iff_chunk_loader_2f1c(ResFile *file, unsigned short *count, unsigned short *out_handle);
extern unsigned short bak_load_image_record_chunked(FileRef *fname);
extern void free_container_pair(int *container);
extern void free_image_record(ImageRecord **record);
extern int null_terminated_count(ImageRecord **table);
extern void unpack_2bpp_to_byte_per_pixel(unsigned char *src, unsigned char *dst, unsigned count);

} // namespace Src
} // namespace Krondor

#endif
