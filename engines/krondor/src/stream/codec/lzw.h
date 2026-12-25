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

#ifndef BAK_LZW_H
#define BAK_LZW_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_nLzwTableSize;
extern unsigned short g_nLzwNextFreeCode;
extern unsigned short g_nLzwMode;
extern unsigned short g_bLzwClearPending;
extern long g_lLzwBestRatio;
extern long g_lLzwRatioThresh;
extern long g_lLzwInputCount;
extern long g_lLzwOutputCount;
extern unsigned char g_lzwHiMask[9];
extern unsigned char g_lzwLoMask[9];
extern unsigned short g_wLzwEncCodeBits;
extern unsigned short g_wLzwEncMaxCode;
extern unsigned short g_wLzwOutBitPos;
extern long g_lLzwOutByteCount;
extern unsigned char g_bLzwEncSeedPending;
extern unsigned short g_wLzwEncCurCode;
extern unsigned char g_lzwEncOutBuf[12];

extern int lzw_reset_state(void);
extern int lzw_decompressor_init(void);
extern int lzw_compress_input(int flush);
extern void lzw_emit_code(int code);
extern long thunk_LDIV_at(long numer, long denom);
extern void lzw_check_ratio(void);
extern void lzw_clear_code_table(long count);

} // namespace Src
} // namespace Krondor

#endif
