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

#ifndef VISIONNAIRE_BASELIB_BUILD_PROGRESS_EVENT_H
#define VISIONNAIRE_BASELIB_BUILD_PROGRESS_EVENT_H

#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/event.h"

namespace Visionnaire {

class BuildProgressEvent : public Event {
public:
	static const int kEventType = 0x1D;

	BuildProgressEvent(int phase, int entryIndex) : _phase(phase), _entryIndex(entryIndex) {
	}

	int GetEventType() const {
		return _eventType;
	}
	int GetEntryIndex() const {
		return _entryIndex;
	}
	// A field-by-field copy.
	Event *Clone() const override {
		return new BuildProgressEvent(*this);
	}

private:
	int _eventType = kEventType;
	int _phase;
	wxString _text;
	int _field50 = 0;
	int _field54 = 0;
	int _entryIndex;
	int _field5C = 0;
	long long _extra[5] = {0, 0, 0, 0, 0};
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_BUILD_PROGRESS_EVENT_H
