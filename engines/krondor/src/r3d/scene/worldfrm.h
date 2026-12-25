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

#ifndef BAK_WORLDFRM_H
#define BAK_WORLDFRM_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern EncounterTable *g_pEncounterTable;

extern void worldframe_encounter_table_load(void);
extern void worldframe_encounter_table_apply(void);
extern void worldframe_enc_tbl_reapply_chap(void);
extern void worldframe_enc_rec_prox(unsigned char *record, int direction);
extern int worldframe_enc_check_visited(unsigned char *pRecord, int bitIndex);
extern void worldframe_debug_print_compass(WorldObject *entry);
extern void worldframe_vislist_cull_occl(unsigned short seg, unsigned short *offsets, long *data, int *count);
extern void worldframe_render_chapter_full(void);
extern void worldframe_render_chapter(int animate);
extern void worldframe_chapter_tick_objects(void);
extern void worldframe_vislist_reorder(unsigned short visible_seg, unsigned short *visible_offsets, int count);

} // namespace Src
} // namespace Krondor

#endif
