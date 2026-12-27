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

#ifndef VISIONNAIRE_VSPLAYER_HANDLERS_TH_TEXT_H
#define VISIONNAIRE_VSPLAYER_HANDLERS_TH_TEXT_H

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vsplayer/tg_text.h"

namespace Visionnaire {

class TGCharacter;

class THText : public TGText, public TEventHandlerInterface {
public:
	/** See TGText: `active` is the record of the text, `object` the text object. */
	THText(const TVisObjRef &active, const TVisObjRef &object, TGCharacter *character, const TVisObjRef &text,
	       TextAlignmentEnum alignment, const TVisObjRef &font, const wxPoint &pos, bool background, bool speech);
	// A second, 2-argument overload - used to recreate a saved text without any of the other overload's extra
	// parameters (the alignment, position and the like are in the saved record, and TGText::Load() restores the
	// rest).
	THText(const TVisObjRef &active, const TVisObjRef &object);
	~THText() override;

	/** A change of a field of the text's record. */
	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_HANDLERS_TH_TEXT_H
