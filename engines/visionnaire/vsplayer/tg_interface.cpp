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

#include "visionnaire/vsplayer/tg_interface.h"

#include "visionnaire/vsplayer/handlers/condition_listener.h"

#include <cstring>

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/tg_action_area.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_command.h"
#include "visionnaire/vsplayer/tg_object_manager.h"
#include "visionnaire/vsplayer/handlers/th_item.h"
#include "visionnaire/vsplayer/tg_place_holder.h"
#include "visionnaire/vsplayer/tg_scroll_button.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/interfaceGame.cpp";

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

// The interface starts opaque and is set up by Init().
TGInterface::TGInterface(const TVisObjRef &ref) : _ref(ref) {
	_alpha = 1.0f;
	_alphaFrom = 0.0f;
	_alphaTarget = 1.0f;
	_alphaDurationMs = 0;
	_scrollBack = nullptr;
	_scrollForward = nullptr;
	_activeCommand = nullptr;
	_activePlaceHolders = 0;

	Init();
}

// The buttons and the items are owned by the interface.
TGInterface::~TGInterface() {
	delete _scrollBack;
	_scrollBack = nullptr;
	delete _scrollForward;
	_scrollForward = nullptr;

	for (TGActionArea *area : _actionAreas)
		delete area;
	_actionAreas.clear();

	for (TGCommand *command : _commands)
		delete command;
	_commands.clear();

	for (TGPlaceHolder *placeHolder : _placeHolders)
		delete placeHolder;
	_placeHolders.clear();

	_buttons.clear();
	_buttonIndex.clear();
	_activePlaceHolders = 0;
	_activeCommand = nullptr;

	for (THItem *item : _items)
		delete item;
	_items.clear();
	_itemIndex.clear();
}

// The key of an id: its four bytes (the original hashes the same way, and compares with TId).
std::uint32_t TGInterface::idKey(const TVisObjRef &object) {
	std::uint32_t key;

	std::memcpy(&key, object.GetId(), sizeof(key));
	return key;
}

// Adds a button to the list of all of them and to their index.
void TGInterface::addButton(TMButton *button) {
	_buttons.push_back(button);
	_buttonIndex[idKey(button->GetRef())] = (int)_buttons.size() - 1;
}

void TGInterface::Init() {
	UpdateActiveStatus();
	InitActiveCommand();

	_background.Set(_ref.GetSprite(kInterfaceSprite));
	SetVisibleSize(0, 0);
	SetWorktopSize(0, 0);
	_bounds = wxRect();

	std::vector<wxPoint> border;

	_ref.GetPoints(kInterfaceBorder, border);
	CreatePolygonsFromPointList(border, _polygons);

	if (!_polygons.empty())
		_bounds = GetBoundingBox(_polygons);

	// the buttons, each made as the kind its type says
	TVList buttons;

	_ref.GetLinks(kInterfaceButtons, TypeOrder::kValue1, buttons);

	for (TVisionaireObject *item : buttons) {
		TVisObjRef button(item);

		if (button.IsEmpty())
			continue;

		switch (button.GetInt(kButtonType)) {
		case 0: {
			TGPlaceHolder *placeHolder = new TGPlaceHolder(button, this);

			_placeHolders.push_back(placeHolder);
			addButton(placeHolder);
			break;
		}
		case 1:
			_scrollBack = new TGScrollButton(button, this);
			addButton(_scrollBack);
			break;
		case 2:
			_scrollForward = new TGScrollButton(button, this);
			addButton(_scrollForward);
			break;
		case 3:
		case 6: {
			TGCommand *command = new TGCommand(button, this);

			_commands.push_back(command);
			addButton(command);
			break;
		}
		case 4: {
			TGActionArea *area = new TGActionArea(button, this);

			_actionAreas.push_back(area);
			addButton(area);
			break;
		}
		default:
			break;
		}
	}

	SetActiveCommand(_ref.GetLink(kInterfaceActiveCommand), false);
	SetObjectsActive(true);

	// (the scroll position is set again, to have everything that depends on it follow)
	_ref.SetValue(kInterfaceItemsScrollPosition, _ref.GetInt(kInterfaceItemsScrollPosition),
	              TSendEventEnum::kSendEvent);
}

void TGInterface::InitActiveCommand() {
	TVisObjRef standard = _ref.GetLink(kInterfaceStandardCommand);

	if (!standard.IsEmpty()) {
		_ref.SetLink(kInterfaceActiveCommand, _ref.GetLink(kInterfaceStandardCommand), false);
		return;
	}

	// (no standard command: the first command button)
	TVList buttons;

	_ref.GetLinks(kInterfaceButtons, TypeOrder::kValue1, buttons);

	for (TVisionaireObject *item : buttons) {
		TVisObjRef button(*item);
		TTButton command(button);

		if (command.IsCommand()) {
			_ref.SetLink(kInterfaceActiveCommand, button, false);
			return;
		}
	}
}

void TGInterface::SetPolygon(const std::vector<wxPoint> &points) {
	CreatePolygonsFromPointList(points, _polygons);

	if (!_polygons.empty())
		_bounds = GetBoundingBox(_polygons);
}

// Except the matrix-transformed drawing.
void TGInterface::Draw() {
	if (!IsActive() || _ref.IsEmpty())
		return;

	UpdateAlpha();
	SetCurrent();

	_background.SetMatrixId(_ref.GetInt(kInterfaceMatrixId));
	_background.Draw(_alpha, 0xFFFFFFFF);

	// an interface that is not shown through a matrix is drawn without them
	bool savedMatrices = true;

	if (_ref.GetInt(kInterfaceMatrixId) == 0) {
		savedMatrices = matricesActive;
		matricesActive = false;
	}

	int scroll = _ref.GetInt(kInterfaceItemsScrollPosition);
	int slot = _activePlaceHolders - 1;
	int itemIndex = scroll + _activePlaceHolders - 1;

	if (itemIndex >= (int)_items.size())
		itemIndex = (int)_items.size() - 1;

	for (size_t i = _buttons.size(); i > 0; i--) {
		TMButton *button = _buttons[i - 1];

		if (button->GetRef().GetInt(kButtonType) != 0) {
			button->Draw();
			continue;
		}

		if (!button->IsActive())
			continue;

		button->Draw();

		if (scroll <= itemIndex && itemIndex - scroll == slot) {
			if (itemIndex >= 0 && itemIndex < (int)_items.size()) {
				wxRect bounds = button->GetBoundingRect();
				THItem *item = _items[itemIndex];

				item->SetCenteredPosition(wxPoint{bounds.GetLeft() + bounds.GetWidth() / 2,
				                                  bounds.GetTop() + bounds.GetHeight() / 2});
				item->Draw();
			} else {
				x_assert(false, "false", kSourceFile, 0x270);
			}

			itemIndex--;
		}

		slot--;
	}

	if (_ref.GetBool(kInterfaceDrawActionText)) {
		// the name of what the cursor is on, centred in the interface's text rectangle
		wxRect area = *_ref.GetRect(kInterfaceActionTextRect);
		TFontManager *fonts = g_pGameControl->GetFontManager();

		fonts->SetCurrentFont(_ref.GetLink(kInterfaceActionTextFont));

		wxString text = gameControl()->GetObjectManager()->GetActionText();
		wxPoint size;

		g_pGameControl->GetFontManager()->GetTextDimension(text, size);

		wxPoint position{area.GetLeft() + (area.GetWidth() >> 1) - (size.x >> 1), area.GetTop()};

		g_pGameControl->GetFontManager()->PrintText(text, TextAlignmentEnum::kLeft, position, _alpha);
	}

	if (_ref.GetInt(kInterfaceMatrixId) == 0)
		matricesActive = savedMatrices;
}

TManagedObject *TGInterface::GetObject(const TVisObjRef &object) const {
	std::uint32_t key = idKey(object);
	std::unordered_map<std::uint32_t, int>::const_iterator button = _buttonIndex.find(key);

	if (button != _buttonIndex.end())
		return _buttons[button->second];

	std::unordered_map<std::uint32_t, int>::const_iterator item = _itemIndex.find(key);

	if (item != _itemIndex.end())
		return _items[item->second];

	return nullptr;
}

/** An interface that is drawn through a matrix (kInterfaceMatrixId, while invMatrix1 is set - unless the game draws
 *  the interfaces alone, kGameShaderExclude 1) has the position of the cursor moved back through it first. */
static wxPoint moveBackThroughMatrix(const TVisObjRef &interface, const wxPoint &pos) {
	if (interface.GetParent().GetInt(kGameShaderExclude) != 1 && interface.GetInt(kInterfaceMatrixId) != 0 &&
	    hasInverseMatrix())
		return transformByInverseMatrix(pos);

	return pos;
}

TManagedObject *TGInterface::GetObject(const wxPoint &pos) const {
	if (!IsActive())
		return nullptr;

	wxPoint position = GetRelativePoint(moveBackThroughMatrix(_ref, pos));
	int scroll = _ref.GetInt(kInterfaceItemsScrollPosition);
	long placeHolders = 0;

	for (TMButton *button : _buttons) {
		bool placeHolder = (button->GetRef().GetInt(kButtonType) == 0);

		if (button->IsInside(position)) {
			// (the place holder gives the item that is shown in it)
			if (placeHolder && placeHolders + scroll < (long)_items.size())
				return _items[placeHolders + scroll];

			return button;
		}

		if (placeHolder)
			placeHolders++;
	}

	return nullptr;
}

bool TGInterface::IsInside(const wxPoint &pos) const {
	wxPoint position = moveBackThroughMatrix(_ref, pos) - GetOrigin();

	if (!IsActive())
		return false;

	if (!_bounds.Contains(position))
		return false;

	if (_polygons.empty())
		return true;

	return IsPointInsidePolygon(position, _polygons);
}

// The place holders that are active show the items from the scroll position on, one each.
TGPlaceHolder *TGInterface::GetPlaceHolder(const TManagedObject *object) const {
	size_t index = _ref.GetInt(kInterfaceItemsScrollPosition);

	for (TGPlaceHolder *placeHolder : _placeHolders) {
		if (!placeHolder->IsActive())
			continue;

		if (index < _items.size() && _items[index] == object)
			return placeHolder;

		index++;
	}

	return nullptr;
}

// The size of the interface is the size of its background; the buttons are shown as their conditions say (the
// scroll arrows by TestActiveObjects()); the commands count the place holders that are active; an active command
// that is not shown any more is replaced by the next one.
void TGInterface::SetObjectsActive(bool update) {
	_background.EnsureSizeValid();

	int width = _background.GetWidth();
	int height = _background.GetHeight();

	SetVisibleSize(width, height);
	SetWorktopSize(width, height);

	_bounds = wxRect{0, 0, width, height};
	_activePlaceHolders = 0;

	for (TMButton *button : _buttons) {
		if (button->GetRef().IsEmpty()) {
			button->SetActive(false);
			continue;
		}

		if (button != _scrollBack && button != _scrollForward) {
			TVisObjRef buttonRef(button->GetRef());

			button->SetActive(IsActiveWithValue(buttonRef, kButtonCondition, kButtonConditionNegate, kButtonValue, kButtonValueInt, kButtonValueOperator));
		}

		if (button->GetRef().GetInt(kButtonType) == 0 && button->IsActive())
			_activePlaceHolders++;
	}

	if (_activeCommand && !_activeCommand->IsActive())
		TTInterface(_ref).SetNextCommand();

	TestActiveObjects();

	if (update)
		gameControl()->UpdateCurrentObject();
}

// The interface is shown or hidden as its record says; shown it sets its objects up, hidden it hides them.
void TGInterface::UpdateActiveStatus() {
	bool active = IsActive();
	bool visible = _ref.GetBool(kInterfaceVisible);

	if (active == visible)
		return;

	SetActive(visible);

	if (visible) {
		SetObjectsActive(true);
		return;
	}

	for (TMButton *button : _buttons)
		button->SetActive(false);

	for (THItem *item : _items)
		item->SetActive(false);
}

// The scroll arrows show when there is something to scroll to (back: the scroll position is above 0; forward:
// there are items beyond the last one that is shown), the items from the scroll position on, as many as there
// are active place holders, show.
void TGInterface::TestActiveObjects() {
	int scroll = _ref.GetInt(kInterfaceItemsScrollPosition);
	int last = _activePlaceHolders + scroll - 1;

	if (_scrollBack) {
		TTCondition condition(_scrollBack->GetRef().GetLink(kButtonCondition));
		bool shown = false;

		if (scroll > 0)
			shown = (_scrollBack->GetRef().GetBool(kButtonConditionNegate) != condition.IsTrue());

		_scrollBack->SetActive(shown);
	}

	if (_scrollForward) {
		TTCondition condition(_scrollForward->GetRef().GetLink(kButtonCondition));
		bool shown = false;

		if (last < (int)_items.size() - 1)
			shown = (_scrollForward->GetRef().GetBool(kButtonConditionNegate) != condition.IsTrue());

		_scrollForward->SetActive(shown);
	}

	for (int i = 0; i < (int)_items.size(); i++)
		_items[i]->SetActive(i >= scroll && i <= last);
}

void TGInterface::StartAnimations() {
	for (TMButton *button : _buttons)
		button->StartAnimation();

	for (THItem *item : _items)
		item->StartAnimation();
}

void TGInterface::ReattachAnimations() {
	for (TMButton *button : _buttons)
		TGAnimation::ReattachAnimations(*button);
}

void TGInterface::RemoveSpritesAndAnimations() {
	for (TMButton *button : _buttons) {
		button->SetActive(false);
		button->RemoveAnimations();
	}

	for (THItem *item : _items)
		item->SetActive(false);
}

void TGInterface::RemoveAllItems() {
	for (THItem *item : _items)
		delete item;

	_items.clear();
}

// The items that are there already are kept (also in their order of the new list), the new ones made (at the
// alpha of the interface), the ones that are not wanted any more are told to the object manager and deleted;
// then the scroll position is kept inside the items.
void TGInterface::UpdateItems(const TVList &items) {
	std::vector<THItem *> kept;

	for (TVisionaireObject *wanted : items) {
		THItem *existing = nullptr;

		for (THItem *item : _items) {
			if (std::memcmp(item->GetRef().GetId(), wanted->GetId(), 4) == 0) {
				existing = item;
				break;
			}
		}

		if (existing) {
			kept.push_back(existing);
			continue;
		}

		THItem *item = new THItem(TVisObjRef(*wanted), true);

		kept.push_back(item);
		item->SetDestAlpha((int)(100.0f * _alpha), 0);
	}

	for (THItem *item : _items) {
		bool wantedStill = false;

		for (TVisionaireObject *wanted : items) {
			if (std::memcmp(item->GetRef().GetId(), wanted->GetId(), 4) == 0) {
				wantedStill = true;
				break;
			}
		}

		if (!wantedStill) {
			gameControl()->GetObjectManager()->NotifyObjectRemoved(item->GetRef());
			delete item;
		}
	}

	_items = kept;

	_itemIndex.clear();

	for (size_t i = 0; i < _items.size(); i++)
		_itemIndex[idKey(_items[i]->GetRef())] = (int)i;

	// the scroll position stays at an item (the nearest start of a page that has one)
	int scroll = _ref.GetInt(kInterfaceItemsScrollPosition);

	if (_items.empty()) {
		scroll = 0;
	} else {
		int step = _ref.GetInt(kInterfaceScrollStepSize);

		if (step > 0) {
			while (scroll >= (int)_items.size())
				scroll -= step;

			if (scroll < 0)
				scroll = 0;
		}
	}

	_ref.SetValue(kInterfaceItemsScrollPosition, scroll, TSendEventEnum::kNoEvent);
	TestActiveObjects();
}

// The fade starts from where it is; without a time it is over at once.
void TGInterface::SetDestAlpha(int percent, int milliseconds) {
	_alphaDurationMs = milliseconds;
	_alphaFrom = _alpha;
	_alphaTarget = (float)percent / 100.0f;

	if (milliseconds == 0 && _alpha != _alphaTarget)
		UpdateAlpha();

	_timer.SetTime();
}

// The buttons and items fade with the interface.
void TGInterface::UpdateAlpha() {
	if (_alphaTarget == _alpha)
		return;

	long elapsed = _timer.GetTime();

	if (elapsed >= _alphaDurationMs)
		_alpha = _alphaTarget;
	else
		_alpha = _alphaFrom + (_alphaTarget - _alphaFrom) * ((float)elapsed / (float)_alphaDurationMs);

	int percent = (int)(100.0f * _alpha);

	for (TMButton *button : _buttons)
		button->SetDestAlpha(percent, 0);

	for (THItem *item : _items)
		item->SetDestAlpha(percent, 0);
}

int TGInterface::GetDestAlpha() const {
	return (int)(100.0f * _alphaTarget);
}

void TGInterface::SetActiveCommand(const TVisObjRef &command, bool update) {
	for (TGCommand *candidate : _commands) {
		if (candidate->GetRef() == command) {
			candidate->SetActiveSprite(true);
			_activeCommand = candidate;
		} else {
			candidate->SetActiveSprite(false);
		}
	}

	if (!update || command.IsEmpty())
		return;

	// the current character and the game take it over
	TGCharacter *character = gameControl()->GetCurrentCharacter();

	if (!character->GetRef().IsEmpty())
		character->GetRef().SetLink(kCharacterActiveCommand, command, false);

	gameControl()->GetGameSystem()->GetGame().SetLink(kGameActiveCommand, command, true);
}

TVisObjRef TGInterface::GetActiveCommand() {
	if (_activeCommand)
		return _activeCommand->GetRef();

	return TVisObjRef();
}

void TGInterface::Load() {
	UpdateActiveStatus();

	StartAnimations();
	ReattachAnimations();

	// the fade the record has: first the alpha it is at, then what it goes to
	SetDestAlpha(_ref.GetInt(kInterfaceVisibility), 0);
	SetDestAlpha(_ref.GetInt(kInterfaceDestVisibility), _ref.GetInt(kInterfaceTimeToDestVisibility));

	SetActiveCommand(_ref.GetLink(kInterfaceActiveCommand), false);
}

} // End of namespace Visionnaire
