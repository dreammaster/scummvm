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

#ifndef BAK_AUDRES_H
#define BAK_AUDRES_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern unsigned char *audres_load_chunk_by_mode(ResFile *file, unsigned int size_lo, unsigned int size_hi,
												unsigned int *out_size, unsigned short allocTag);
extern void audres_release_buffer_chain(AudFragNode *head);
extern int audres_stream_find_tagged_record(int stream, unsigned char tag);
extern void *audres_load_sorted_chain(int stream_id);
extern AudFragNode *audres_sorted_list_insert(AudFragNode *head, AudFragNode *new_node);
extern int audres_resource_read_fragmented(int stream_id, AudFragNode *fragment_list,
										   unsigned char *out_buf, int header_size, int tag);

} // namespace Src
} // namespace Krondor

#endif
