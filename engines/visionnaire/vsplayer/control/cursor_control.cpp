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

#include "visionnaire/vsplayer/control/cursor_control.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/tg_item.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

TCursorControl::~TCursorControl() {
	delete _heldItem;
	for (SCursor *cursor : _cursors) {
		if (!cursor)
			continue;
		TGAnimation::UnloadAnimation(cursor->downImage);
		TGAnimation::UnloadAnimation(cursor->upImage);
		delete cursor;
	}
}

// The images of the cursor are the animations the cursor object links (the active one, kCursorActiveAnimation,
// and the inactive one) - played once (no loops) and named after the cursor and the state.
void TCursorControl::GetSCursor(const TVisObjRef &source, SCursor &out) {
	out.id = PackVisId(source.GetId());

	out.downImage = source.GetLink(kCursorActiveAnimation);
	out.downImage.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kSendEvent);
	out.downImage.SetName(TCharHolder(wxString(source.GetName().c_str().ToStdWstring() + L" (active)")));

	out.upImage = source.GetLink(kCursorInactiveAnimation);
	out.upImage.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kSendEvent);
	out.upImage.SetName(TCharHolder(wxString(source.GetName().c_str().ToStdWstring() + L" (inactive)")));
}

void TCursorControl::AnimationStopped(TGAnimation *animation) {
	if (_currentAnimation == animation)
		_currentAnimation = nullptr;
}

wxString TCursorControl::GetOwnerName() const {
	return wxString(L"C");
}

TId TCursorControl::GetOwnerId() const {
	return TId(-1, -1);
}

void TCursorControl::ClearCurrentAnimation() {
	_currentAnimation = nullptr;
}

void TCursorControl::Draw() {
	if (_heldItem) {
		_heldItem->SetCenteredPosition(_position);
		_heldItem->Draw();
		return;
	}
	if (_currentAnimation) {
		_currentAnimation->SetPosition(_position, -1.0f);
		_currentAnimation->Draw(1.0f, 0xFFFFFFFFu, -1);
	}
}

void TCursorControl::setActiveCursorImage(bool useActiveImage) {
	if (_activeCursor == _cursors.end())
		return;
	SCursor *cursor = *_activeCursor;
	if (cursor->active == useActiveImage)
		return;
	cursor->active = useActiveImage;
	if (_currentAnimation) {
		TGAnimation::HideAnimation(_currentAnimation, this);
		_currentAnimation = nullptr;
	}
	TVisObjRef &image = useActiveImage ? cursor->downImage : cursor->upImage;
	_currentAnimation = TGAnimation::StartAnimation(image, this, false, 100.0f, -1);
}

void TCursorControl::SetActiveCursor() {
	setActiveCursorImage(true);
}

void TCursorControl::SetInactiveCursor() {
	setActiveCursorImage(false);
}

void TCursorControl::SetCursorPosition(int x, int y) {
	_position.x = x;
	_position.y = y;
}

wxPoint TCursorControl::GetPositionNextToCursor() const {
	wxPoint pos = _position;
	if (_heldItem)
		return _heldItem->GetPositionNextToItem();
	if (_currentAnimation) {
		if (TSprite *sprite = _currentAnimation->GetCurrentSprite()) {
			float width = sprite->GetSizedWidth();
			TVisObjRef dataObject = _currentAnimation->GetDataObject();
			if (const wxPoint *pt = dataObject.GetPoint(kAnimationCenter))
				pos.x = static_cast<int>(static_cast<float>(pos.x) + (width - static_cast<float>(pt->x)));
		}
	}
	return pos;
}

void TCursorControl::SetMoveObject(const TVisObjRef &item) {
	delete _heldItem;
	_heldItem = nullptr;
	if (!item.IsEmpty())
		_heldItem = new TGItem(item, false);
}

void TCursorControl::ReleaseMoveObject() {
	if (!_heldItem)
		return;

	delete _heldItem;
	_heldItem = nullptr;
	bool detectable = gameControl()->GetObjectManager()->IsCurrentObjectDetectable();
	setActiveCursorImage(detectable);
}

bool TCursorControl::IsActiveMoveObject() const {
	return _heldItem != nullptr;
}

bool TCursorControl::IsCursorActive() {
	if (_activeCursor == _cursors.end())
		return false;
	return (*_activeCursor)->active;
}

static bool matchesCursorId(SCursor *cursor, int cursorId, bool byId) {
	if (byId)
		return cursor->id == cursorId;
	for (int linkedId : cursor->linkedIds)
		if (linkedId == cursorId)
			return true;
	return false;
}

void TCursorControl::SetCursor(bool useActiveImage, int cursorId, bool byId) {
	_activeCursor = _cursors.end();
	for (std::vector<SCursor *>::iterator it = _cursors.begin(); it != _cursors.end(); ++it) {
		if (matchesCursorId(*it, cursorId, byId)) {
			_activeCursor = it;
			break;
		}
	}

	// (a cursor that is not known leaves the image that is shown as it is)
	if (_activeCursor == _cursors.end())
		return;

	if (_currentAnimation) {
		TGAnimation::HideAnimation(_currentAnimation->GetDataObject());
		_currentAnimation = nullptr;
	}

	SCursor *cursor = *_activeCursor;
	cursor->active = useActiveImage;
	TVisObjRef &image = useActiveImage ? cursor->downImage : cursor->upImage;
	_currentAnimation = TGAnimation::StartAnimation(image, this, false, 100.0f, -1);
}

void TCursorControl::SetCursor(int cursorId, bool byId) {
	bool useActiveImage = _activeCursor != _cursors.end() && (*_activeCursor)->active;
	SetCursor(useActiveImage, cursorId, byId);
}

void TCursorControl::Clear() {
	delete _heldItem;
	_heldItem = nullptr;
	for (SCursor *cursor : _cursors) {
		if (!cursor)
			continue;
		TGAnimation::UnloadAnimation(cursor->downImage);
		TGAnimation::UnloadAnimation(cursor->upImage);
		delete cursor;
	}
	_cursors.clear();
	_activeCursor = _cursors.end();
	_position = wxPoint();
	_currentAnimation = nullptr;
}

void TCursorControl::LoadCursor(const TVisObjRef &cursor) {
	int id = PackVisId(cursor.GetId());
	for (SCursor *existing : _cursors)
		if (existing->id == id)
			return;

	SCursor *newCursor = new SCursor();
	newCursor->id = id;
	GetSCursor(cursor, *newCursor);
	TGAnimation::PreloadAnimation(newCursor->downImage);
	TGAnimation::PreloadAnimation(newCursor->upImage);
	_cursors.push_back(newCursor);
	_activeCursor = _cursors.end();
}

void TCursorControl::LinkButtonCursor(int cursorId, int linkedId) {
	for (SCursor *cursor : _cursors) {
		if (cursor->id == cursorId) {
			cursor->linkedIds.push_back(linkedId);
			return;
		}
	}
}

} // End of namespace Visionnaire
