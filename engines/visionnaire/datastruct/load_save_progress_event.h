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

#ifndef VISIONNAIRE_DATASTRUCT_LOAD_SAVE_PROGRESS_EVENT_H
#define VISIONNAIRE_DATASTRUCT_LOAD_SAVE_PROGRESS_EVENT_H

#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/event.h"

namespace Visionnaire {

class LoadSaveProgressEvent : public Event {
public:
	LoadSaveProgressEvent(int table, bool flag) : _table(table), _flag(flag) {
	}
	/** A named progress step (ProgressLoad, ...): the text is the wx command
	 *  string, the flag 0. */
	explicit LoadSaveProgressEvent(const wxString &message) : _message(message), _table(0), _flag(false) {
	}

	Event *Clone() const override {
		return new LoadSaveProgressEvent(*this);
	}

	int GetTable() const {
		return _table;
	}
	bool GetFlag() const {
		return _flag;
	}

private:
	int _eventType = 0x26;
	wxString _message;
	int _table;
	bool _flag;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_LOAD_SAVE_PROGRESS_EVENT_H
