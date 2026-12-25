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

#ifndef BAK_STAT_H
#define BAK_STAT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_abStatMin[17];
extern unsigned short g_awStatMax[17];
extern unsigned char g_abStatClampMin[17];
extern unsigned char g_abStatClampMax[17];
extern unsigned char g_abStatRatio[17];
extern unsigned char g_abStatRatioBase[17];
extern unsigned char g_abStatRatioMax[17];

extern int stat_party_all_above_pct(int percent);
extern unsigned int stat_actor_get(Combatant *actor, int stat_idx, int mode);
extern unsigned int stat_combatant_modify(Combatant *actor, int stat_idx, long delta, int mode);
extern unsigned int stat_party_find_extreme(int stat_id, int param_2, short *result_out);
extern void stat_party_broadcast_status_op(int stat_idx, long delta, int mode);
extern unsigned int stat_combatant_apply_condition(Combatant *actor, int stat_idx, int amount);
extern void stat_modifier_table_insert(Combatant *actor, ActorStatModifier *pNewMod);
extern void stat_actor_clear_mods_mask(Combatant *actor, unsigned short mask);
extern void stat_combatant_heal(Combatant *combatant, int amount_pct);
extern void stat_party_heal_all(int amount);
extern void stat_actor_recalc_equip_bonuses(Combatant *actor);
extern void stat_apply_modifier(unsigned short *mod, int *stat);

} // namespace Src
} // namespace Krondor

#endif
