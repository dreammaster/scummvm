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

#ifndef BAK_PROXIM_H
#define BAK_PROXIM_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern ProximityZoneSettings *g_pCurProximityZoneRec;
extern unsigned short g_nProximityTableCount;
extern ProximityZone **g_pProximityTable;

extern void proximity_table_load(char *file);
extern void proximity_table_free(void);
extern unsigned char proximity_scan_list(ProximityScanHit *out_hit, WorldPos2 *pos, unsigned short record_seg,
										 unsigned short *record_offsets, int count);
extern char proximity_check_index(ProximityScanHit *out_hit, WorldPos2 *pos,
								  ProximityRecord *pRecord);
extern void proximity_vec2_long_rotate_q14(long *xy, int angle);
extern unsigned char *proximity_record_vertex_ptr(ProximityZone *zone, int vertex_idx);
extern unsigned char proximity_point_test(ProximityScanHit *out_hit, WorldPos2 *pos,
										  ProximityZone *zone, ProximityRecord *pRecord,
										  char check_first_vertex);
extern unsigned char proximity_polygon_contains(ProximityPolygon *poly, int point_x, int point_y);
extern int proximity_interp_height(ProximityPolygon *poly, int point_x, int point_y);

} // namespace Src
} // namespace Krondor

#endif
