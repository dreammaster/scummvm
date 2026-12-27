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

#include "visionnaire/vsplayer/tg_item.h"

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_place_holder.h"
#include "visionnaire/vsplayer/actions/tg_action_info.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/cursor_control.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

// The top left corner of a picture of the given size that is centred on `center`.
static wxPoint centredCorner(const wxPoint &center, const TSprite &sprite) {
	wxPoint corner;

	corner.x = center.x - (int)sprite.GetSizedWidth() / 2;
	corner.y = center.y - (int)sprite.GetSizedHeight() / 2;
	return corner;
}

// The item is active from the start, its animation (if any) plays once.
TGItem::TGItem(const TVisObjRef &ref, bool animated) : TMObject(ref, animated) {
	_bypassReachCheck = true;
	_skipFinalPostExecution = false;
	_active = false;

	TVisObjRef animation = _objRef.GetLink(kObjectAnimation);

	if (!animation.IsEmpty())
		animation.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kNoEvent);

	TMObject::SetActive(true);
}

// The picture (the animation's current one, or the item's own) is moved so that it is centred on the item's
// position.
void TGItem::Draw() {
	if (_currentAnimation && _currentAnimation->IsSpriteIndexValid()) {
		TPictureIO *sprite = _currentAnimation->GetCurrentSprite();

		if (sprite) {
			sprite->RefreshSprite(false);
			_currentAnimation->SetPosition(centredCorner(_centeredPosition, *sprite), -1.0f);
		}
	} else {
		_sprite.RefreshSprite(false);
		_sprite.SetPosition(centredCorner(_centeredPosition, _sprite), -1.0f);
	}

	TManagedObject::Draw();
}

// The first active interface that has a place holder for the item gets the event.
void TGItem::HandlePreExecution(TGEventInfo &info) {
	std::list<TGInterface *> interfaces = gameControl()->GetActiveInterfaces();

	for (TGInterface *shown : interfaces) {
		TGPlaceHolder *placeHolder = shown->GetPlaceHolder(this);

		if (placeHolder) {
			placeHolder->ExecuteEvent(info);
			break;
		}
	}
}

// A click (mouse event 1, 3 or 4) that no action was run for.
void TGItem::HandlePostExecution(TGEventInfo &info, const TGActionInfo &actionInfo) {
	bool click = (info.mouseEvent == 1 || info.mouseEvent == 3 || info.mouseEvent == 4);

	if (actionInfo.flag4 || !info.action.IsEmpty() || !click) {
		TManagedObject::HandlePostExecution(info, actionInfo);
		return;
	}

	TVisObjRef game = _objRef.GetVisionaire()->GetGame();
	bool dragged = false;

	if (game.GetBool(kGameDraggableItems) && info.command.GetBool(kButtonDraggable)) {
		g_pGameControl->GetCursorControl()->SetMoveObject(_objRef);
		dragged = true;
	}

	int command = info.command.GetInt(kButtonCommandType);

	if (command == 1 || command == 2 || dragged) {
		game.SetLink(kGameUsedItem, _objRef, true);
		game.SetValue(kGameUsedItemPicked, dragged, TSendEventEnum::kSendEvent);
		return;
	}

	TManagedObject::HandlePostExecution(info, actionInfo);
}

void TGItem::StartAnimation() {
	if (!IsActive())
		return;

	TVisObjRef animation = _objRef.GetLink(kObjectAnimation);

	if (animation.IsEmpty() || _currentAnimation)
		return;

	SetActive(false);
	SetActive(true);
}

wxPoint TGItem::GetPositionNextToItem() const {
	TPictureIO *sprite = const_cast<TPictureIO *>(&_sprite);
	wxPoint position = _centeredPosition;

	if (_currentAnimation && _currentAnimation->IsSpriteIndexValid()) {
		sprite = _currentAnimation->GetCurrentSprite();

		if (!sprite)
			return position;
	}

	sprite->RefreshSprite(false);
	position.x += (int)sprite->GetSizedWidth() / 2;
	return position;
}

} // End of namespace Visionnaire
