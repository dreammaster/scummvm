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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_CURSOR_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_CURSOR_CONTROL_H

#include "common/std/vector.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/id.h"
#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/vsplayer/control/s_cursor.h"
#include "visionnaire/vsplayer/managed/t_animation_owner.h"

namespace Visionnaire {

class TGAnimation;
class TGItem;

class TCursorControl : public TPaintControl, public TAnimationOwner {
public:
	~TCursorControl() override;

	wxPoint GetPositionNextToCursor() const;

	void SetCursor(bool useActiveImage, int cursorId, bool byId);
	// Forwards into the overload above, reusing whatever _activeCursor's own `active` flag currently is as
	// `useActiveImage` (false if there is no active entry).
	void SetCursor(int cursorId, bool byId);
	void Clear();
	void LoadCursor(const TVisObjRef &cursor);
	void LinkButtonCursor(int cursorId, int linkedId);
	void SetCursorPosition(int x, int y);
	bool IsActiveMoveObject() const;
	void SetMoveObject(const TVisObjRef &object);
	void ReleaseMoveObject();
	void SetInactiveCursor();
	void SetActiveCursor();
	bool IsCursorActive();

	void Draw() override;

	void ClearCurrentAnimation();

	// TAnimationOwner
	void AnimationStopped(TGAnimation *animation) override;
	wxString GetOwnerName() const override;
	TId GetOwnerId() const override;

private:
	void GetSCursor(const TVisObjRef &source, SCursor &out);

	void setActiveCursorImage(bool useActiveImage);

	Std::vector<SCursor *> _cursors;
	Std::vector<SCursor *>::iterator _activeCursor = _cursors.end();
	wxPoint _position;
	TGAnimation *_currentAnimation = nullptr;
	TGItem *_heldItem = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_CURSOR_CONTROL_H
