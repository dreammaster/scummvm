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

#ifndef BAK_IFFREAD_H
#define BAK_IFFREAD_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern IffResReader *iff_reader_find(FileRef *key);
extern void bakfile_reset_preserve_cursor(IffResReader *reader);
extern int strncmp_eq(char *a, char *b, int n);
extern IffResReader *cache_slot_read(IffResReader *dst, FileRef *key);
extern int cache_slot_write(IffResReader *record);
extern ResFile *cached_file_open(char *filename);
extern long chunk_seek_rollback(IffResReader *reader);
extern long chunk_seek(ResFile *handle, char *chunk_id, int mode);
extern unsigned long cached_file_chunk_size(ResFile *file);
extern int cached_file_close(ResFile *file);
extern int is_file_cached(FileRef *key);

} // namespace Src
} // namespace Krondor

#endif
