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

#include "krondor/src/include/structs.h"
#include "krondor/src/stream/bufload/loadchnk.h"
#include "krondor/src/stream/resload/iffread.h"
#include "krondor/src/stream/bufload/strmload.h"

namespace Krondor {
namespace Src {

void far *bak_load_chunk(FileRef *file, char *chunk_id, int mode) {
	void far *out_buf;
	int opened;
	ResFile *fp;

	opened = 0;
	out_buf = 0;
	if (is_file_cached(file) == 0) {
		opened = 1;
		fp = cached_file_open(file);
	} else {
		fp = file;
	}
	if (fp != 0 && chunk_seek(fp, chunk_id, mode) != -1L) {
		out_buf = stream_load_to_buffer(fp, cached_file_chunk_size(fp), (unsigned long *)0, 1);
	}
	if (opened) {
		cached_file_close(fp);
	}
	return out_buf;
}

} // namespace Src
} // namespace Krondor
