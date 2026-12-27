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

#ifndef VISIONNAIRE_VSPLAYER_HANDLERS_CONDITION_LISTENER_H
#define VISIONNAIRE_VSPLAYER_HANDLERS_CONDITION_LISTENER_H

// Not an original class: the part of THObject, THButton, THItem and THScene that is the same in all of them.

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"

namespace Visionnaire {

/** Registers `handler` for the change of every variable of `condition` and adds them to
 *  `variables`. `path` is the compound conditions that are being looked at (empty at the
 *  start), to find a condition that refers to itself: that is logged, not followed. */
void RegisterConditionHandlers(TEventHandlerInterface *handler, TVisObjRef &condition, TVList &path,
                               TVList &variables);

/** Stops listening to all the variables in `variables` and forgets them. */
void UnRegisterConditionHandlers(TEventHandlerInterface *handler, TVList &variables);

/** BasicEntity::IsActive (engine 5.3): whether an object or button is shown. */
bool IsActiveWithValue(TVisObjRef &ref, int conditionField, int negateField, int valueField, int intField, int operatorField);

/** BasicEntity::RegisterCondVal (engine 5.3): `RegisterConditionHandlers` for the condition, and the variable `valueField` is
 *  listened to as well (its ValueInt changes). Everything `variables` held before is forgotten first. */
void RegisterConditionAndValue(TEventHandlerInterface *handler, TVisObjRef &ref, int conditionField, int valueField, TVList &variables);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_HANDLERS_CONDITION_LISTENER_H
