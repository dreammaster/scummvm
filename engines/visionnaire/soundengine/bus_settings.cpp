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

#include "common/formats/json.h"

#include "visionnaire/soundengine/bus_settings.h"

namespace Visionnaire {

Common::JSONValue *parseBusSettings(const Common::String &text) {
	Common::String json(text);

	for (uint i = 0; i < json.size(); i++) {
		if (json[i] == '\'')
			json.setChar('"', i);
		else if (json[i] == '`')
			json.setChar('\'', i);
	}

	return Common::JSON::parse(json);
}

const Common::JSONValue *jsonMember(const Common::JSONValue *object, const char *name) {
	if (!object || !object->isObject())
		return nullptr;

	return object->asObject().getValOrDefault(name, nullptr);
}

uint jsonSize(const Common::JSONValue *array) {
	return (array && array->isArray()) ? array->asArray().size() : 0;
}

double jsonValueNumber(const Common::JSONValue *value, double fallback) {
	if (value && value->isNumber())
		return value->asNumber();

	if (value && value->isBool())
		return value->asBool() ? 1.0 : 0.0;

	return fallback;
}

double jsonNumber(const Common::JSONValue *object, const char *name, double fallback) {
	return jsonValueNumber(jsonMember(object, name), fallback);
}

float jsonFloat(const Common::JSONValue *object, const char *name, float fallback) {
	return (float)jsonNumber(object, name, fallback);
}

int jsonInt(const Common::JSONValue *object, const char *name, int fallback) {
	return (int)jsonNumber(object, name, fallback);
}

Common::String jsonString(const Common::JSONValue *object, const char *name) {
	const Common::JSONValue *value = jsonMember(object, name);

	return (value && value->isString()) ? value->asString() : Common::String();
}

} // End of namespace Visionnaire
