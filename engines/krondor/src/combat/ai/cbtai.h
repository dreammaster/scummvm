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

#ifndef BAK_CBTAI_H
#define BAK_CBTAI_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern EncounterAiTurnFn *g_encounter_ai_turn_table[8];
extern unsigned char __dat_153c[128];

extern int combat_ai_try_cast_heal(Combatant *caster);
extern int combat_ai_turn_kind6(Combatant *actor);
extern int combat_ai_turn_packet_10006(Combatant *actor);
extern int combat_ai_turn_packet_20006(Combatant *actor);
extern int combat_ai_turn_packet_40006(Combatant *actor);
extern int combat_ai_turn_packet_50006(Combatant *actor);
extern int combat_ai_turn_packet_30006(Combatant *actor);
extern int combat_ai_try_aoe_cast_spell_7(Combatant *actor);
extern void combat_ai_actor_cast_spell(Combatant *caster, Combatant *target, int spell_id);
extern void combat_ai_resolve_attack_attempt(Combatant *attacker, Combatant *target,
											 int spell_id);
#ifndef V102CD
extern void combat_ai_resolve_hit(Combatant *attacker, Combatant *target, int damage, int dir);
#endif
extern int combat_ai_pick_action(Combatant *actor);
extern int combat_ai_execute_turn(Combatant *actor, int param_2, unsigned int param_3);
extern int combat_ai_pick_heal_spell(Combatant *caster, Combatant *target);
extern void combat_ai_take_turn(Combatant *actor);

} // namespace Src
} // namespace Krondor

#endif
