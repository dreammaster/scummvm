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
#include "krondor/src/stream/codec/codec.h"
#include "krondor/src/stream/codec/lzhuf.h"
#include "krondor/src/stream/codec/lzhopen.h"
#include "krondor/src/sys/dosmem.h"

namespace Krondor {
namespace Src {

int near lzss_alloc_codec_buffers(void) {
	g_wLzhEncInitialized = 0;
	g_lzhPutBuf = 0;
	g_lzhPutLen = '\0';

	g_pLzssLson = (unsigned short far *)alloc_far(0x2002UL, 0L);
	g_pLzssRson = (unsigned short far *)alloc_far(0x2202UL, 0L);
	g_pLzssDad = (unsigned short far *)alloc_far(0x2002UL, 0L);
	*(unsigned long *)&g_pLzssTextBuf = *(unsigned long *)&g_pCurStreamDesc->pScratch;
	return 0;
}

int near lzh_stream_open(void) {
	g_wLzhDecInitialized = 0;
	g_lzh_bit_buf = 0;
	g_lzh_bit_count = '\0';
	*(unsigned long *)&g_pLzssTextBuf = *(unsigned long *)&g_pCurStreamDesc->pScratch;
	return 0;
}

} // namespace Src
} // namespace Krondor
