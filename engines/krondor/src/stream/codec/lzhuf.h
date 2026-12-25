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

#ifndef BAK_LZHUF_H
#define BAK_LZHUF_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_lzh_bit_buf;
extern unsigned char g_lzh_bit_count;
extern unsigned short g_lzhPutBuf;
extern unsigned char g_lzhPutLen;
extern unsigned char g_lzhPLen[64];
extern unsigned char g_lzhPCode[64];
extern unsigned char g_lzhDCode[256];
extern unsigned char g_lzhDLen[256];
extern unsigned short g_wLzhDecInitialized;
extern unsigned short g_wLzhEncLastBitVal;
extern unsigned char *g_pLzssTextBuf;
extern unsigned short *g_pLzhParent;
extern unsigned short *g_pLzhFreq;
extern unsigned short *g_pLzssDad;
extern short g_nLzhEncLastBitCount;
extern unsigned short *g_pLzhSon;
extern unsigned short g_wLzhEncInitialized;
extern short g_nLzssMatchPosition;
extern unsigned short *g_pLzssRson;
extern unsigned short *g_pLzssLson;
extern short g_nLzssMatchLength;
extern unsigned long g_dwLzhDecBytesTarget;
extern unsigned long g_dwLzhDecBytesOut;
extern unsigned short g_wLzhDecR;
extern short g_nLzhDecMatchIdx;
extern short g_nLzhDecMatchLen;
extern unsigned short g_wLzhDecMatchBack;
extern unsigned short g_wLzhDecPaused;
extern short g_nLzhEncLastMatchLen;
extern unsigned short g_wLzhEncS;
extern unsigned short g_wLzhEncR;
extern short g_nLzhEncLookaheadLen;
extern unsigned short g_wLzhEncCurChar;
extern short g_nLzhEncEmitIdx;
extern unsigned short g_wLzhEncPaused;

extern void lzh_init_huffman_freq_tables(void);
extern void lzss_insert_node(int r);
extern void lzss_delete_node(int p);
extern int lzh_get_bit(void);
extern int lzh_get_byte(void);
extern void lzh_put_bits(char nbits, unsigned int bits);
extern void lzh_start_huff(void);
extern void lzh_huff_update_leaf(int leaf_index);
extern void lzh_encode_char(int code);
extern void lzh_encode_position(unsigned int position);
extern void lzh_encode_end(void);
extern unsigned short lzh_decode_char(void);
extern int lzh_encode(int flush);
extern int lzh_decode(void);
extern int lzh_ring_buffer_write(void);
extern int lzh_decode_match_emit(void);

} // namespace Src
} // namespace Krondor

#endif
