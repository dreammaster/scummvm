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

#ifndef VISIONNAIRE_GRAPHICSLIB_T_SPRITE_HANDLE_H
#define VISIONNAIRE_GRAPHICSLIB_T_SPRITE_HANDLE_H

// A ref-counted handle to a cached GPU sprite/texture; TPictureIO holds one while it has a loaded image
// resident.

#include "common/std/vector.h"

namespace Visionnaire {

/** One part of the texture of a sprite (the sprites are cut up when a texture cannot be as big as they are): the
 *  rectangle of the part in the picture. The rest of it - the texture and its coordinates - is the backend's. */
struct TSpritePartHandle {
	int left = 0;
	int top = 0;
	int right = 0;
	int bottom = 0;
};

class TSpriteHandle {
public:
	void AddRef();
	void Release();
	int GetRefCount() const;
	int GetMemorySize() const {
		return _memorySize;
	}
	void SetMemorySize(int size) {
		_memorySize = size;
	}

	~TSpriteHandle();

	/** Null: no hit testing by pixel. */
	unsigned char *transparencyBitmap = nullptr;
	int bitmapRowBytes = 0;
	int width = 0;
	int height = 0;
	Std::vector<TSpritePartHandle *> parts;

private:
	int _memorySize = 0;
	int _refCount = 1;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_T_SPRITE_HANDLE_H
