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

#ifndef BAK_STREAM_H
#define BAK_STREAM_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern int stream_open(int codec_kind, ResFile *file, char *mode, unsigned long size);
extern int stream_open_from_memory(int codec_id, unsigned char *pSrc, char *mode, unsigned long size);
extern int stream_close(int stream_id);
extern unsigned int stream_read(int handle, void *dest, unsigned int count);
extern unsigned int stream_write(int stream_id, void *pSrc, unsigned int count);
extern unsigned long stream_size(int stream_id);
extern long stream_seek(int handle, long position, int origin);
extern int stream_rewind(int stream_id);

} // namespace Src
} // namespace Krondor

#endif
