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

#ifndef BAK_CHUNKRD_H
#define BAK_CHUNKRD_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern int g_nChunk_session_owns_close;

extern unsigned long chunkread_fread_far_large(char *dst, unsigned long len, ResFile *file);
extern int chunkread_session_close(ResFile *file);
extern ResFile *chunkread_session_open(FileRef *file, char *chunk_id);
extern void *chunkread_read_all_far(FileRef *file, char *chunk_id);

} // namespace Src
} // namespace Krondor

#endif
