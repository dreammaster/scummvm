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

#include "visionnaire/vsplayer/handlers/condition_listener.h"

#include <cwchar>
#include <string>

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

// Adds "'name' (id: n)" and the suffix to the text of the way down to a condition.
static void appendCondition(std::wstring &text, const TVisObjRef &condition, const wchar_t *suffix) {
	std::wstring name = condition.GetName().c_str().ToStdWstring();
	wchar_t number[16];

	swprintf(number, 16, L"%d", PackVisId(condition.GetId()));
	text += L"'" + name + L"' (id: " + number + L")" + suffix;
}

// A condition that is a variable is listened to; one that is made of two others lists them (one level at a time:
// a condition that is already on the way down is a cycle, which is logged).
void RegisterConditionHandlers(TEventHandlerInterface *handler, TVisObjRef &condition, TVList &path,
                               TVList &variables) {
	if (condition.GetBool(kConditionIsVariable)) {
		condition.RegisterEventHandler(handler, TEventEnum::kChanged);
		variables.push_back(condition);
		return;
	}

	for (TVisionaireObject *item : path) {
		if (condition == *item) {
			if (wxLog::loglevel > 0) {
				// the way down to it
				std::wstring chain;

				for (TVisionaireObject *step : path)
					appendCondition(chain, TVisObjRef(step), L" - ");

				appendCondition(chain, condition, L"");

				TVisObjRef first(path.front());

				wxLog::logexpanded(L"Condition '%s' (id: %d) has a cyclic reference: %s", first.GetName().c_str().wc_str(),
				                   PackVisId(first.GetId()), wxString(chain).wc_str());
			}
			return;
		}
	}

	path.push_back(condition);

	// (Night of the Rabbit: a condition lists the conditions it is made of, any number of them, in ConditionConditions; before
	// that it has two, Condition1 and Condition2)
	TVList conditions;

	if (g_engineVersion >= EngineVersion::k503) {
		condition.GetLinks(kConditionConditions, TypeOrder::kValue0, conditions);
	} else {
		TVisObjRef first = condition.GetLink(kConditionCondition1);
		TVisObjRef second = condition.GetLink(kConditionCondition2);

		if (!first.IsEmpty())
			RegisterConditionHandlers(handler, first, path, variables);
		if (!second.IsEmpty())
			RegisterConditionHandlers(handler, second, path, variables);
	}

	for (TVisionaireObject *item : conditions) {
		TVisObjRef child(item);

		if (!child.IsEmpty())
			RegisterConditionHandlers(handler, child, path, variables);
	}

	path.pop_back();
}

void UnRegisterConditionHandlers(TEventHandlerInterface *handler, TVList &variables) {
	for (TVisionaireObject *item : variables)
		TVisObjRef(item).UnRegisterEventHandler(handler);

	variables.clear();
}

bool IsActiveWithValue(TVisObjRef &ref, int conditionField, int negateField, int valueField, int intField, int operatorField) {
	// (only engine 5.3 has values that show an object or a button)
	TVisObjRef value(g_engineVersion >= EngineVersion::k53 ? ref.GetLink(valueField) : TVisObjRef());
	TTCondition condition(ref.GetLink(conditionField));
	bool active = false;

	if (!condition.IsEmpty() || value.IsEmpty())
		active = condition.IsTrue() != ref.GetBool(negateField);

	if (value.IsEmpty())
		return active;

	int current = value.GetInt(kValueInt);
	int number = ref.GetInt(intField);

	switch (ref.GetInt(operatorField)) {
	case 0:
		active |= (current == number);
		break;
	case 1:
		active |= (current != number);
		break;
	case 2:
		active |= (current <= number);
		break;
	case 3:
		active |= (current < number);
		break;
	case 4:
		active |= (current >= number);
		break;
	case 5:
		active |= (current > number);
		break;
	default:
		break;
	}

	return active;
}

void RegisterConditionAndValue(TEventHandlerInterface *handler, TVisObjRef &ref, int conditionField, int valueField, TVList &variables) {
	UnRegisterConditionHandlers(handler, variables);

	TVisObjRef value(g_engineVersion >= EngineVersion::k53 ? ref.GetLink(valueField) : TVisObjRef());

	if (!value.IsEmpty()) {
		value.RegisterEventHandler(handler, TEventEnum::kChanged);
		variables.push_back(value);
	}

	TVisObjRef condition(ref.GetLink(conditionField));

	if (!condition.IsEmpty()) {
		TVList path;

		RegisterConditionHandlers(handler, condition, path, variables);
	}
}

} // End of namespace Visionnaire
