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

#ifndef VISIONNAIRE_VSPLAYER_T_PAINT_CONTROL_H
#define VISIONNAIRE_VSPLAYER_T_PAINT_CONTROL_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

struct FloatPoint {
	float x = 0.0f;
	float y = 0.0f;
};

class TPaintControl {
public:
	TPaintControl() = default;
	virtual ~TPaintControl();
	virtual void Prepare();
	virtual void Draw();

	void InitControl(int width, int height);

	static TPaintControl *GetCurrent();
	void SetCurrent();
	bool IsActive() const;
	void SetActive(bool active);
	const wxPoint &GetScrollPos() const;
	void SetScrollPos(const wxPoint &pos);
	void SetScrollPos(const wxRealPoint &pos);
	bool IsScrollable() const;
	void SetIsScrollable(bool scrollable);
	int GetWorktopWidth() const;
	int GetWorktopHeight() const;
	// Sets the worktop size and makes its area the whole of it.
	void SetWorktopSize(int width, int height);
	// Sets the worktop size and an area within it (clamped to the worktop:
	// a negative or past-the-end edge snaps to the worktop's own), then
	// re-clamps the scroll position.
	void SetWorktopArea(const wxRect &area, int width, int height);
	wxRect GetWorktopArea() const;
	const FloatPoint &GetFloatScrollPos() const;
	// Despite the name, `position` is the new absolute scroll coordinate
	// (TGScene::InitialiseBackground() passes a saved scroll position), kept
	// inside the worktop area for the current visible size.
	void AdjustWindowHorizontal(float position);
	void AdjustWindowVertical(float position);
	const wxSize &GetVisibleSize() const;
	void SetVisibleSize(int width, int height);
	const wxPoint &GetOrigin() const;
	void SetOrigin(int x, int y);
	// Converts a screen-space position to one relative to this surface: scroll position added, origin
	// subtracted.
	wxPoint GetRelativePoint(const wxPoint &pos) const;

private:
	bool _active = true;
	bool _scrollable = false;
	FloatPoint _floatScrollPos;
	wxPoint _scrollPos;
	wxPoint _origin;
	wxSize _worktopSize;
	wxRect _worktopArea;
	wxSize _visibleSize;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_T_PAINT_CONTROL_H
