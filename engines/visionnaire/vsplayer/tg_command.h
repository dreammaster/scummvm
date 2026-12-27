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

#ifndef VISIONNAIRE_VSPLAYER_TG_COMMAND_H
#define VISIONNAIRE_VSPLAYER_TG_COMMAND_H

#include "visionnaire/vsplayer/handlers/th_button.h"

namespace Visionnaire {

class TGCommand : public THButton {
public:
	TGCommand(const TVisObjRef &ref, TGInterface *owner) : THButton(ref, owner) {
	}

	/** A click makes the command the active one of its interface (then the event goes on as
	 *  usual). */
	void ExecuteEvent(TGEventInfo &info) override;
	/** Whether it is the standard command of its interface (the one that is active when no
	 *  other was chosen). */
	bool IsStandardCommand() const;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_COMMAND_H
