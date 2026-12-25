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

#ifndef BAK_SPELLFX_H
#define BAK_SPELLFX_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_aPalEventBitMask[9];
extern unsigned char g_event_caption_glyph_table[9];
extern ImageRecord **g_pCastBmp;

extern void spellfx_cast_and_dispatch(void);
extern void spellfx_palette_fade_slot0(short caster_slot, short damage, int effect_param);
extern void spellfx_combat_play_hit_effect(short caster_slot, short damage, int effect_param);
extern void spellfx_overworld_pal_fade_slot2(short caster_slot, short damage, int effect_param);
extern void spellfx_combat_damage_flash_sfx(short param_1, short param_2, int param_3);
extern void spellfx_palette_event_with_sound(short param_1, short param_2, int param_3);
extern void spellfx_show_msg_pal_fade(short param_1, short param_2, int param_3);
extern void spellfx_save_then_cmap_recs(short target, short damage);
extern void spellfx_combat_roll_outcome(short param_1, short param_2);
extern void spellfx_save_cmap_scene_events(short target, short damage);
extern TimerEventEntry *spellfx_pal_event_timer_upsert(unsigned short param_1, long param_2);
extern void spellfx_pal_event_mask_upd(TimerEventEntry *entry);
extern int spellfx_event_mask_test_bit(int param_1);
extern short spellfx_actor_has_ration(WorldObject *entry);
extern short spellfx_actor_has_special_item(WorldObject *entry);
extern void spellfx_run_request_cmap_dialog(int request_type);
extern void spellfx_cast_bmp_load(void);
extern void spellfx_cast_bmp_free(void);
extern void spellfx_draw_events_caption(void);
extern void spellfx_party_member_take_damage(short roster_slot, short damage);

} // namespace Src
} // namespace Krondor

#endif
