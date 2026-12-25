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

#ifndef BAK_CODEC_H
#define BAK_CODEC_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern unsigned char *g_pCodecScratchFp;
extern CodecVtable g_codec_vtable[4];
extern unsigned char g_abLowBitMaskByWidth[9];
extern StreamDesc *g_pCurStreamDesc;
extern unsigned char *g_pCurStreamRingBuf;
extern unsigned char g_bCurStreamCodecId;
extern ResFile *g_pCurStreamFp;
extern unsigned char *g_pStreamReadDst;
extern unsigned char *g_pCurCodecScratch;
extern StreamDesc *g_apStreamSlots[100];
extern int g_nStreamBytesWritten;
extern unsigned short g_wCodecBytesRemaining;
extern unsigned char g_bCurStreamOpMode;
extern unsigned char g_bCurStreamDescFlags;
extern char *g_pCurStreamSrcCursor;
extern unsigned char g_codecRawTransitBuf[50];
extern unsigned char g_bssgap_5de5;
extern IffResReader g_chunkSeekSaveIffReader;
extern IffResReader g_iff_reader_pool[4];

extern int codec_passthrough_bytes(void);
extern int codec_rle_read(void);
extern int codec_flush_ring(void);
extern int codec_raw_read(unsigned char *dst, unsigned int count);
extern int stream_getc(void);
extern int codec_raw_block_read(void *dest, unsigned int count);
extern int codec_rle_literal_run(unsigned int param_1);
extern int codec_rle_repeat_byte(int value, int count);
extern int codec_emit_byte(int byte_val);
extern int stream_putc(int c);
extern int stream_select(int stream_id);
extern int mode_has_read(char *mode);
extern void free_if_not_null(void *ptr);
extern int stream_release_slot(int slot);
extern int stream_alloc_slot(char *mode);
extern int codec_init(int codec_id, char *mode);
extern void stream_drain_chunk_window(void);
extern unsigned int stream_consume(int stream_id, unsigned int count);

} // namespace Src
} // namespace Krondor

#endif
