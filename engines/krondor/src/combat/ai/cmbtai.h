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

#ifndef BAK_CMBTAI_H
#define BAK_CMBTAI_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern CombatAiActionFn *g_combat_ai_action_table[8];
extern unsigned short g_bActorAdjacentToTarget;
extern unsigned char __dat_1492[138];

extern int combataipath_actor_walk_path(Combatant *actor, int ranged);
extern int combataipath_low_health_action(Combatant *actor);
extern int combataipath_action_6(Combatant *actor);
extern int combataipath_action_100_1(Combatant *actor);
extern int combataipath_action_100_2(Combatant *actor);
extern int combataipath_action_60064(Combatant *actor);
extern int combataipath_action_50064(Combatant *actor);
extern int combataipath_action_30064(Combatant *actor);
extern int combataipath_action_40064(Combatant *actor);
extern void combataipath_select_target(Combatant *actor, int max_dist, int target_mode);
extern void combataipath_followup_action(Combatant *actor);
extern int combataipath_follow_tgt_check(Combatant *actor, int max_dist, int target_mode);
extern void combataipath_select_action(Combatant *actor);

} // namespace Src
} // namespace Krondor

#endif
