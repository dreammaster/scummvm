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

#ifndef VISIONNAIRE_UTILS_EVENT_H
#define VISIONNAIRE_UTILS_EVENT_H

// A queued event object, owned by the vec<pair<Event*,EventHandler*>>
// EventHandler::AddPendingEvent()/ProcessPendingEvents() maintain (see event_handler.h) - ProcessPendingEvents()
// deletes each one (via its own virtual destructor) once dispatched.

namespace Visionnaire {

class Event {
public:
	virtual ~Event() = default;

	virtual Event *Clone() const;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_EVENT_H
