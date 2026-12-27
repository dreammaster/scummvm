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

#ifndef VISIONNAIRE_UTILS_T_SIGNAL_SLOT_H
#define VISIONNAIRE_UTILS_T_SIGNAL_SLOT_H

#include "visionnaire/utils/t_signal_data.h"

namespace Visionnaire {

class TSignalSlot {
public:
	virtual ~TSignalSlot() = default;

	/** Handles a message; the answer (of the same type as the message, with its result in the
	 *  fields the message type says) goes to `result`. */
	virtual void Signal(const TSignalData &signal, TSignalData &result) {
		// (no sound system: it answers every question with 0)
		result = TSignalData{};
		result.type = signal.type;
		result.value = 0;
	}
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_T_SIGNAL_SLOT_H
