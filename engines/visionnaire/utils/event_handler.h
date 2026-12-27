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

#ifndef VISIONNAIRE_UTILS_EVENT_HANDLER_H
#define VISIONNAIRE_UTILS_EVENT_HANDLER_H

// A thread-safe queue of (Event, owning handler) pairs: AddPendingEvent() clones the event and enqueues it,
// ProcessPendingEvents() dispatches and deletes each queued event under one global critical section.

namespace Visionnaire {

class Event;

class EventHandler {
public:
	virtual ~EventHandler() = default;

	virtual void HandleEvent(Event *event);

	void ProcessPendingEvents();
	void AddPendingEvent(Event *event);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_EVENT_HANDLER_H
