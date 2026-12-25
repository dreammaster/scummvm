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
#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/audio/res/audresld.h"
#include "krondor/src/io/resource.h"
#include "krondor/src/io/resfar.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/stream/resload/iffread.h"
#include "krondor/src/audio/res/audload.h"
#include "krondor/src/audio/engine/auditer.h"
#include "krondor/src/audio/engine/audstop.h"

namespace Krondor {
namespace Src {

ResFile *audio_resource_load_chunk(FileRef *file, int chunk_id) {
	long found_offset;
	long buf_size;
	MusicChunkEntry far *entry;
	int i;

	if (chunk_id == 0 || file != g_music_archive || g_music_archive == 0) {
		if (g_music_archive != file && g_music_archive_owned != 0) {
			cached_file_close(g_music_archive);
			g_music_archive = 0;
			g_music_archive_owned = 0;
		}
		if (is_file_cached(file) != 0) {
			g_music_archive = file;
		} else {
			if ((g_music_archive = cached_file_open(file)) == 0)
				goto cleanup;
			g_music_archive_owned = 1;
		}
		audio_stop(0);
		res_fseek(g_music_archive, 0xcL, SEEK_SET);
		if (res_fread(&buf_size, 4, 1, g_music_archive) != 1)
			goto cleanup;
		if (g_pMusicChunkBuf != 0)
			release_buffer(g_pMusicChunkBuf, 10);
		if ((g_pMusicChunkBuf =
				 (MusicChunkHeader far *)pool_acquire_buffer((unsigned long)(buf_size + 4), 10)) == 0)
			goto cleanup;
		if (res_fread_far(&g_pMusicChunkBuf->nMagic, buf_size, 1,
						  g_music_archive) != 1)
			goto cleanup;
		if (g_pMusicChunkBuf->nMagic != 2)
			goto cleanup;
		g_pMusicChunkBuf->pEntries = (MusicChunkEntry far *)(&g_pMusicChunkBuf->bFlag + 1);
	}
	if (chunk_id > 0 && audio_iter(chunk_id) != 0)
		return g_music_archive;

	entry = g_pMusicChunkBuf->pEntries;
	if (chunk_id > 0) {
		for (i = 0; i < g_pMusicChunkBuf->nEntries; i++, entry++) {
			if (entry->nId == chunk_id) {
				found_offset = entry->nOffset;
				break;
			}
		}
		if (res_fseek(g_music_archive, found_offset + 4, SEEK_SET) != 0 || found_offset == 0)
			goto cleanup;
		if (music_chunk_load_and_link(g_music_archive, g_pMusicChunkBuf->bFlag) == 0)
			return 0;
	} else {
		for (i = 0; i < g_pMusicChunkBuf->nEntries; i++, entry++) {
			if (res_fseek(g_music_archive, entry->nOffset + 4, SEEK_SET) != 0 ||
				music_chunk_load_and_link(g_music_archive, g_pMusicChunkBuf->bFlag) == 0)
				goto cleanup;
		}
	}
	return g_music_archive;

cleanup:
	if (g_music_archive != 0 && g_music_archive_owned != 0)
		cached_file_close(g_music_archive);
	if (g_pMusicChunkBuf != 0)
		release_buffer(g_pMusicChunkBuf, 10);
	audio_stop(0);
	g_music_archive = 0;
	g_pMusicChunkBuf = 0;
	return 0;
}

} // namespace Src
} // namespace Krondor
