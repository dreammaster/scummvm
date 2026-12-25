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

#ifndef BAK_POLYGON_H
#define BAK_POLYGON_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_wDrawPolyTopVertexOff;
extern unsigned short g_wDrawPolyBottomVertexOff;
extern unsigned short g_wDrawPolyChain1VertexCount;
extern unsigned short g_wDrawPolyChain2VertexCount;
extern unsigned short g_wDrawPolyChainRemaining;
extern unsigned short g_wDrawPolyEdgeWalkOff;
extern unsigned short g_wRasterEdgeColumnOff;
extern short g_nDrawPolyLastVertexX;
extern short g_nDrawPolyLastVertexY;
extern unsigned short g_wDrawPolySpanBufRetSeg;
extern unsigned short g_wDrawPolyOutlineVertexCount;
extern unsigned short g_wDrawPolyClipReplayByteCount;
extern unsigned char g_bRasterSpanDiStride;
extern unsigned char g_bDrawPolyReplayPending;

extern void fill_spans_dispatch(unsigned short off, unsigned short seg);
extern void blit_rect_buf_dispatch(unsigned char *far_ptr);
extern int draw_polygon(int count, int *xs, int *ys);
extern void draw_polygon_edges(void);
extern void state_machine_enter_state2_a(void);
extern void rasterize_polygon_edge(void);
extern void state_machine_enter_state2_b(void);
extern void rasterize_polygon_edge_steep(void);
extern void rasterize_polygon_edge_steep_b(void);
extern void state_machine_disp_tbl_5d80(void);

} // namespace Src
} // namespace Krondor

#endif
