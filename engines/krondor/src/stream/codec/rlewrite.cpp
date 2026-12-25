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
#include "krondor/src/stream/codec/rlewrite.h"
#include "krondor/src/stream/codec/codec.h"

namespace Krondor {
namespace Src {

void near codec_rle_emit_run(int flush) {
	unsigned char tail;
	unsigned char head;
	unsigned int remaining;
	int runLen;
	unsigned int scanIdx;
	unsigned char isRepeat;
	unsigned char nextTail;
	register unsigned char *pRing;
	unsigned int runByte;

	pRing = g_pCurStreamRingBuf;
	tail = g_pCurStreamDesc->bRingTail;
	head = g_pCurStreamDesc->bRingHead;

	while ((remaining = (unsigned int)head - (unsigned int)tail & 0x7f) != 0) {
		runByte = 0xffff;
		scanIdx = (unsigned int)tail;
		runLen = 1;
		do {
			if (pRing[scanIdx] == runByte) {
				runLen++;
			} else {
				if (runLen >= 3)
					break;
				runLen = 1;
			}
			runByte = (unsigned int)pRing[scanIdx];
			++scanIdx;
		} while ((unsigned int)head != (scanIdx &= 0x7f));

		isRepeat = 0;
		if (runLen >= 3) {
			nextTail = (unsigned char)scanIdx - (char)runLen & 0x7f;
			if (nextTail == tail) {
				isRepeat = 0x80;
				nextTail = (unsigned char)scanIdx;
			}
		} else {
			nextTail = head;
		}
		runLen = (unsigned int)nextTail - (unsigned int)tail & 0x7f;
		if (runLen == (int)remaining && runLen < 0x7f && flush == 0)
			break;
		stream_putc((unsigned int)runLen | isRepeat);
		if (isRepeat & 0x80) {
			stream_putc(runByte);
			tail = tail + (char)runLen & 0x7f;
		} else {
			while (runLen-- != 0) {
				stream_putc((unsigned int)pRing[tail++]);
				tail &= 0x7f;
			}
		}
	}

	g_pCurStreamDesc->bRingTail = tail;
	g_pCurStreamDesc->bRingHead = head;
}

} // namespace Src
} // namespace Krondor
