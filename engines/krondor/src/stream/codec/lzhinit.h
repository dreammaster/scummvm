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

#ifndef BAK_LZHINIT_H
#define BAK_LZHINIT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_wLzwCodeBits;
extern unsigned short g_wLzwMaxCode;
extern unsigned short g_wLzwNextCode;
extern unsigned short g_wLzwResetWidthPending;
extern unsigned short g_wLzwLastByte;
extern unsigned short g_wLzwPrevCode;
extern unsigned short g_wLzwNewCode;
extern unsigned char *g_pLzwScratchTail;
extern unsigned short g_wLzwInBitPos;
extern unsigned short g_wLzwInBufBitsTotal;
extern unsigned char g_bLzwNeedSeedCode;
extern unsigned char g_bLzwOutputSuspended;

extern void lzh_decoder_init(void);
extern void lzh_module_unused_stub_a(void);
extern void lzh_module_unused_stub_b(void);

} // namespace Src
} // namespace Krondor

#endif
