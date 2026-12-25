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

#ifndef BAK_PROXSCAN_H
#define BAK_PROXSCAN_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nVisibleEntryCount;
extern unsigned short g_wVisibleEntrySegment;
extern unsigned short *g_pwVisibleEntryOffsets;
extern long g_aFilterTable[43];
extern long *g_pVisibleEntryDistances;

extern void proxscan_filter_table_load(void);
extern void proxscan_scratch_alloc(void);
extern void proxscan_scratch_free(void);
extern void proxscan_full(ViewContext *widget);
extern void proxscan_run(VisibleEntryList *list, long *party_pos);
extern void proxscan_filter_by_distance(long *origin);
extern void proxscan_object_list(long *origin);
extern void proxscan_all_zones_for_encounter(ViewContext *pContext);
extern void proxscan_encounter_records(VisibleEntryList *list, long *party_pos);
extern int proxscan_vis_rec_kind_0e3e(void);
extern int proxscan_paged_find_next_type0f(WorldObject **out_entry);
extern void proxscan_visibility(ViewContext *pViewContext);
extern void proxscan_region_bucket(VisibleEntryList *region, long *party_pos);
extern void proxscan_world_objects(long *p_pos);
extern void proxscan_paged_dispatch_all(void);
extern void proxscan_paged_list_dispatch(VisibleEntryList *list, long *party_pos);
extern void proxscan_paged_dispatch_by_type(long *p_coords);
extern void proxscan_draw_cmap_inset_markers(void);
extern void proxscan_draw_zone_vis_marks(VisibleEntryList *list, long *position);
extern void proxscan_draw_visible_markers(long *p_position);
extern void proxscan_draw_fixed_object_marks(long *p_position);
extern void proxscan_broadcast_scene_events(void);
extern void proxscan_rndr_zone_recs_near(VisibleEntryList *list, long *position);
extern void proxscan_draw_vis_marks_near(long *position);
extern void proxscan_notify_actors_near(long *position);

} // namespace Src
} // namespace Krondor

#endif
