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

#ifndef VISIONNAIRE_VSPLAYER_TG_INTERFACE_H
#define VISIONNAIRE_VSPLAYER_TG_INTERFACE_H

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/baselib/t_polygon_list.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/picture.h"

namespace Visionnaire {

class TGActionArea;
class TGCommand;
class TGPlaceHolder;
class TGScrollButton;
class THItem;
class TManagedObject;
class TMButton;

enum class TInterfacePositionEnum {
	kDockTopStacked = 0,    // y = accumulated top offset, x = 0; reserves height
	kDockBottomStacked = 1, // y flush against the current bottom edge; reserves height
	kDockTopRow = 2,        // x = accumulated left offset, y = 0; reserves width
	kFixedReserveWidth = 3, // a stored point, but also reserves width like case 2
	kFixed = 4,             // a stored point, no space reserved
	kDraggableClamped = 5,  // follows the mouse while being dragged; always clamped on-screen
};

class TGInterface : public TPaintControl {
public:
	explicit TGInterface(const TVisObjRef &ref);
	~TGInterface() override;

	/** Draws the background, the buttons (the place holders with their items) and the text of
	 *  the action that is under the cursor. */
	void Draw() override;

	const TVisObjRef &GetRef() const {
		return _ref;
	}
	TVisObjRef &GetRef() {
		return _ref;
	}

	/** Makes the interface as the record says: shown or not, the active command, the
	 *  background and border, and all the buttons. */
	void Init();
	/** Takes the standard command of the interface as the active one (or else the first
	 *  command button). */
	void InitActiveCommand();
	/** The border polygon is made from these points (and the bounds from it). */
	void SetPolygon(const std::vector<wxPoint> &points);

	// The button or item with that id.
	TManagedObject *GetObject(const TVisObjRef &object) const;
	/** The button, or the item that is in the place holder, at a screen position. */
	TManagedObject *GetObject(const wxPoint &pos) const;
	/** Whether the position is in the interface (its bounds and border). */
	bool IsInside(const wxPoint &pos) const;
	/** The place holder that shows the item (null when none does). */
	TGPlaceHolder *GetPlaceHolder(const TManagedObject *object) const;

	/** Makes the buttons and items show or hide, as their conditions say and the size of the
	 *  background gives the interface's size; with `update` the object under the cursor is
	 *  looked for again. */
	void SetObjectsActive(bool update);
	/** Shows or hides the interface as its record says. */
	void UpdateActiveStatus();
	/** Shows the scroll arrows and the items that are to be shown at the scroll position. */
	void TestActiveObjects();
	void StartAnimations();
	void ReattachAnimations();
	/** Lets go of the sprites and animations of all buttons and items (an interface that
	 *  leaves the screen). */
	void RemoveSpritesAndAnimations();

	/** The items of the interface are made to be those: the ones it has already are kept, the
	 *  new ones made, the ones that are not there any more removed. */
	void UpdateItems(const TVList &items);
	/** Deletes all the items. */
	void RemoveAllItems();
	/** Takes over what a loaded saved game has for the interface. */
	void Load();

	/** The interface fades to `percent` in `milliseconds`. */
	void SetDestAlpha(int percent, int milliseconds);
	/** The step of the fade: the alpha of the interface, given to all buttons and items. */
	void UpdateAlpha();
	/** The percent the interface fades to. */
	int GetDestAlpha() const;

	/** Makes that command button the active one (its "active" sprite is shown, the others
	 *  show the other one); with `update` the current character and the game are told. */
	void SetActiveCommand(const TVisObjRef &command, bool update);
	/** The record of the active command button (an empty reference when none). */
	TVisObjRef GetActiveCommand();

protected:
	TVisObjRef _ref;
	float _alpha;
	float _alphaFrom;
	float _alphaTarget;
	int _alphaDurationMs;
	TTimer _timer;
	wxRect _bounds;
	TPolygonList _polygons;
	TPictureIO _background;
	std::vector<TGActionArea *> _actionAreas;
	std::vector<TGCommand *> _commands;
	std::vector<THItem *> _items;
	TGScrollButton *_scrollBack;
	TGScrollButton *_scrollForward;
	std::vector<TGPlaceHolder *> _placeHolders;
	std::vector<TMButton *> _buttons;
	std::unordered_map<std::uint32_t, int> _buttonIndex;
	std::unordered_map<std::uint32_t, int> _itemIndex;
	TGCommand *_activeCommand;
	int _activePlaceHolders;

private:
	/** The key of an id in the indexes above. */
	static std::uint32_t idKey(const TVisObjRef &object);
	/** Adds a button to the list of all of them and to their index. */
	void addButton(TMButton *button);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_INTERFACE_H
