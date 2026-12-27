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

#include "visionnaire/vstables/records.h"

#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// A condition is either a variable (its value is the field kConditionValue) or a combination of two other
// conditions (each possibly negated) with AND/OR, possibly negated as a whole.
bool TTCondition::IsTrue(TVList &evaluating) const {
	if (IsEmpty())
		return true;

	if (GetBool(kConditionIsVariable))
		return GetBool(kConditionValue);

	for (TVisionaireObject *condition : evaluating) {
		if (!(*this == *condition))
			continue;

		if (wxLog::loglevel > 0) {
			std::wstring chain;

			for (TVisionaireObject *entry : evaluating) {
				wchar_t text[512];

				swprintf(text, 512, L"'%ls' (id: %d) ", entry->GetName().c_str().c_str(), entry->GetId24());
				chain += text;
			}
			wchar_t last[512];
			swprintf(last, 512, L"'%ls' (id: %d)", GetName().c_str().c_str(), GetObjectPointer()->GetId24());
			chain += last;

			wxLog::logexpanded(L"Tried to evaluate condition '%ls' (id: %d) which has a cyclic reference: %ls",
			                   evaluating.front()->GetName().c_str().c_str(), evaluating.front()->GetId24(),
			                   chain.c_str());
		}
		return false;
	}

	if (g_engineVersion < EngineVersion::k503) {
		// (up to 5.0.1 a condition combines two conditions)
		TTCondition first(GetLink(kConditionCondition1));
		TTCondition second(GetLink(kConditionCondition2));

		evaluating.push_back(*this);
		bool a = first.IsTrue(evaluating);
		bool b = second.IsTrue(evaluating);
		evaluating.pop_back();

		if (GetBool(kConditionCondition1Negate))
			a = !a;
		if (GetBool(kConditionCondition2Negate))
			b = !b;

		bool result;
		if (GetInt(kConditionOperator) == 0)
			result = a && b;
		else
			result = (GetInt(kConditionOperator) == 1) ? (a || b) : a;

		// a missing operand leaves the other one
		if (first.IsEmpty())
			result = b;
		if (second.IsEmpty())
			result = a;

		if (GetBool(kConditionReturnNegate))
			result = !result;
		return result;
	}

	// Night of the Rabbit: a condition combines any number of conditions, ConditionConditions (links), each
	// inverted when its flag in ConditionConditionsNegate (a list of booleans) says so; ConditionOperator 0 is
	// the AND of all of them, 1 the OR of all of them, any other operator gives false.
	TVList conditions;
	std::vector<bool> negate;

	GetLinks(kConditionConditions, TypeOrder::kValue0, conditions);
	GetBools(kConditionConditionsNegate, negate);

	evaluating.push_back(*this);

	std::vector<bool> results;
	size_t index = 0;

	for (TVisionaireObject *object : conditions) {
		if (object && !object->IsEmpty()) {
			TTCondition condition{TVisObjRef(object)};
			bool value = condition.IsTrue(evaluating);

			if (index < negate.size() && negate[index])
				value = !value;
			results.push_back(value);
		}
		index++;
	}
	evaluating.pop_back();

	// (the value of ConditionIsVariable, false here, when there is no result at all)
	bool result = false;

	if (results.size() == 1) {
		result = results[0];
	} else if (results.size() > 1) {
		int op = GetInt(kConditionOperator);

		if (op == 0) {
			result = results[0];
			for (size_t i = 1; i < results.size(); i++)
				result = result && results[i];
		} else if (op == 1) {
			result = results[0];
			for (size_t i = 1; i < results.size(); i++)
				result = result || results[i];
		}
	}

	if (GetBool(kConditionReturnNegate))
		result = !result;
	return result;
}

bool TTCondition::IsTrue() const {
	TVList evaluating;

	return IsTrue(evaluating);
}

// Sets the value of a variable condition; false if this isn't one or it already has that value.
bool TTCondition::SetTo(bool value) {
	if (IsEmpty())
		return false;
	if (!GetBool(kConditionIsVariable))
		return false;
	if (GetBool(kConditionValue) == value)
		return false;

	SetValue(kConditionValue, value, TSendEventEnum::kSendEvent);
	return true;
}

} // End of namespace Visionnaire
