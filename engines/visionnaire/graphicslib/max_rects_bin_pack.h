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

#ifndef VISIONNAIRE_GRAPHICSLIB_MAX_RECTS_BIN_PACK_H
#define VISIONNAIRE_GRAPHICSLIB_MAX_RECTS_BIN_PACK_H

// Rectangle packing for font glyphs, after Jukka Jylanki's public domain MaxRects bin packer.

#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class MaxRectsBinPack {
public:
	MaxRectsBinPack() = default;

	/** The bin is `width` x `height`, with the rectangles that may be turned (`allowFlip`); it is empty. */
	void Init(int width, int height, bool allowFlip);
	/** Takes all of the rectangles out. */
	void Clear();
	/** How much of the bin the placed rectangles fill (0 to 1). */
	float Occupancy();

	/** The place for a `width` x `height` rectangle that has the lowest top side (and then the lowest left side); `bestY`
	 *  is the top side (the y + height), `bestX` the left side. The rectangle (empty if there is no room) is returned. */
	wxRect FindPositionForNewNodeBottomLeft(int width, int height, int &bestY, int &bestX);
	/** The rectangle is taken from the free ones, it is a placed one. */
	void PlaceRect(wxRect node);

	int _binWidth = 0;
	int _binHeight = 0;
	bool _allowFlip = false;
	Std::vector<wxRect> _used;
	Std::vector<wxRect> _free;

private:
	/** The free rectangle `freeNode` is cut up round `usedNode` (the pieces are added to _free); false if they do not touch. */
	bool SplitFreeNode(wxRect freeNode, wxRect &usedNode);
	/** Takes away the free rectangles that are in other free ones. */
	void PruneFreeList();
	static bool IsContainedIn(const wxRect &a, const wxRect &b);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_MAX_RECTS_BIN_PACK_H
