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

#ifndef VISIONNAIRE_DATASTRUCT_EVENT_HANDLER_H
#define VISIONNAIRE_DATASTRUCT_EVENT_HANDLER_H

namespace Visionnaire {

class TVisionaireObject;

/** The kinds of change a handler can register for; 1, "a value or link
 *  changed", is the only one in use (name invented). */
enum class TEventEnum : int {
	kChanged = 1
};

class TEventHandlerInterface {
public:
	virtual void OnEvent(TEventEnum event, int field, TVisionaireObject *object) = 0;

protected:
	~TEventHandlerInterface() = default;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_EVENT_HANDLER_H
