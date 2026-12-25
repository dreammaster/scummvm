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

#include "krondor/src/stream/codec/codec.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/stream/codec/lzhinit.h"
#include "krondor/src/sys/farptr.h"

namespace Krondor {
namespace Src {

unsigned char g_bLzwOutputSuspended;
unsigned char g_bLzwNeedSeedCode;
unsigned short g_wLzwInBufBitsTotal;
unsigned short g_wLzwInBitPos;
unsigned char far *g_pLzwScratchTail;
unsigned short g_wLzwNewCode;
unsigned short g_wLzwPrevCode;
unsigned short g_wLzwLastByte;
unsigned short g_wLzwResetWidthPending;
unsigned short g_wLzwNextCode;
unsigned short g_wLzwMaxCode;
unsigned short g_wLzwCodeBits;

void near lzh_decoder_init(void) {
	register int j;
	int i;

	memset_far(g_pCurCodecScratch, '\0', 0x3aa1L);
	g_wLzwMaxCode = (1 << (g_wLzwCodeBits = 9)) - 1;
	for (i = 0xff; i >= 0; i--) {
		((unsigned int huge *)g_pCurCodecScratch)[i] = 0;
		*(g_pCurCodecScratch + i + 0x2720) = i & 0xff;
	}
	g_wLzwNextCode = 0x101;
	g_wLzwResetWidthPending = 0;
	g_bLzwNeedSeedCode = 1;
	g_bLzwOutputSuspended = 0;
	g_wLzwInBitPos = 0;
	g_wLzwInBufBitsTotal = 0;
	g_pLzwScratchTail = g_pCurCodecScratch + 0x3720;
}

void near lzh_module_unused_stub_a(void) {
}

void near lzh_module_unused_stub_b(void) {
}

} // namespace Src
} // namespace Krondor
