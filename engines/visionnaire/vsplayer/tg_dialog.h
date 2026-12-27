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

#ifndef VISIONNAIRE_VSPLAYER_TG_DIALOG_H
#define VISIONNAIRE_VSPLAYER_TG_DIALOG_H

#include "common/std/vector.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

enum class TMouseMessageEnum;

class TGDialog : public TTDialog {
public:
	TGDialog();
	~TGDialog();

	/** Makes the dialog from `dialog` (an empty one: no dialog). */
	void SetDialog(const TVisObjRef &dialog);
	/** Ends the dialog: nothing is shown any more. */
	void Clear();

	/** The dialog record (what the saved game keeps as the current dialog). */
	const TVisObjRef &GetTarget() const {
		return *this;
	}

	void Draw();
	void HandleMouseMove(const wxPoint &pos);
	/** The player clicks: on an arrow it scrolls, on a part it is picked. */
	void HandleMouseClick();
	/** The wheel (12: up, 13: down) scrolls like the arrows do (at most every 10 ms). */
	void HandleMouseWheel(TMouseMessageEnum msg);

	/** The part under the mouse (-1: none). */
	int GetCurrentDialogPart() const {
		return _hovered;
	}
	bool IsActiveDialogPart() const {
		return _hovered != -1;
	}
	/** Where the lines of the dialog are on the screen (the ones that are shown now). */
	const Std::vector<wxRect> &GetLineRects() const {
		return _lineRects;
	}
	/** (Night of the Rabbit) The first line that is shown (the scroll position of the lines). */
	int GetCurrentScrollPosition() const {
		return _scroll;
	}
	/** The character the dialog is of (the dialog record's own character, or the one above). */
	TVisObjRef GetDialogCharacter() const;

	// Nothing is kept of a dialog but the record itself.
	void Load() {
	}
	void Save() {
	}

private:
	/** The arrows are shown when there is more than the area shows. */
	void SetScrollButtons();
	/** Adds a line of the action: `link` says (or does) command `command`; `speaker` is who says it. */
	static void AddActionPart(TVisObjRef &action, const TVisObjRef &link, int command, const TVisObjRef &speaker,
	                          TMoveOrderEnum order);
	/** The available parts of `dialog` as the player sees them: is one there? */
	static bool HasAvailablePart(const TVisObjRef &dialog);

	Std::vector<wxString> _lines;
	Std::vector<wxRect> _lineRects;
	Std::vector<int> _lineParts;
	TVList _parts;
	int _hovered;
	bool _canScrollUp;
	bool _canScrollDown;
	bool _hoverUp;
	bool _hoverDown;
	TVisObjRef _activeFont;
	TVisObjRef _normalFont;
	TVisObjRef _partner;
	TTimer _wheelTimer;
	wxRect _area;
	TPictureIO _activeScrollUp;
	TPictureIO _inactiveScrollUp;
	TPictureIO _activeScrollDown;
	TPictureIO _inactiveScrollDown;
	TPictureIO _background;
	int _scroll;
	int _lineSpacing;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_DIALOG_H
