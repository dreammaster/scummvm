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

#include "visionnaire/utils/event_handler.h"

#include <utility>
#include <vector>

#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/event.h"

namespace Visionnaire {

namespace {
wxCriticalSection eventSection;
std::vector<std::pair<Event *, EventHandler *>> vec;
}  // namespace

void EventHandler::HandleEvent(Event */*event*/) {
}

void EventHandler::ProcessPendingEvents() {
	wxCriticalSectionLocker locker(eventSection);
	for (auto &entry : vec) {
		entry.second->HandleEvent(entry.first);
		delete entry.first;
	}
	vec.clear();
}

void EventHandler::AddPendingEvent(Event *event) {
	wxCriticalSectionLocker locker(eventSection);
	vec.push_back({event->Clone(), this});
}

} // End of namespace Visionnaire
