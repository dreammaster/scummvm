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

#ifndef VISIONNAIRE_SOUNDENGINE_BUS_SETTINGS_H
#define VISIONNAIRE_SOUNDENGINE_BUS_SETTINGS_H

// Reading the settings of an audio bus, which are JSON text.

#include "common/str.h"

namespace Common {
class JSONValue;
}

namespace Visionnaire {

/** The settings (in the text single quotes are double ones, backticks are single ones); null when not JSON. */
Common::JSONValue *parseBusSettings(const Common::String &text);

/** The member of an object, null when there is none. */
const Common::JSONValue *jsonMember(const Common::JSONValue *object, const char *name);
/** The length of an array, 0 for anything else. */
uint jsonSize(const Common::JSONValue *array);
/** A number or a boolean (0 or 1) as a number. */
double jsonValueNumber(const Common::JSONValue *value, double fallback = 0.0);
double jsonNumber(const Common::JSONValue *object, const char *name, double fallback = 0.0);
float jsonFloat(const Common::JSONValue *object, const char *name, float fallback = 0.0f);
int jsonInt(const Common::JSONValue *object, const char *name, int fallback = 0);
/** Empty for anything but a string. */
Common::String jsonString(const Common::JSONValue *object, const char *name);

/** The factor of a volume in decibels. */
float gainOfDecibels(float decibels);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_BUS_SETTINGS_H
