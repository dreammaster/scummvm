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

#ifndef VISIONNAIRE_GRAPHICSLIB_SPRITE_CACHE_H
#define VISIONNAIRE_GRAPHICSLIB_SPRITE_CACHE_H

// The cache of the sprites (the textures of the pictures) that the graphics backend keeps, in the base class
// TGraphicsInterface.

#include "common/std/list.h"
#include "common/std/map.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TSpriteHandle;

class TSpriteCache {
public:
	TSpriteCache() = default;
	~TSpriteCache();

	/** The size of the cache in megabytes (20 to 500; the sizes outside are logged and the nearest one is used). The limit that
	 *  is left when it is cleaned up is 90% of it (at least 10 MB). */
	void SetCacheSize(int megabytes);
	/** How many sprites are in the cache. */
	size_t GetSpriteCount() const;
	/** The sprite with this name (null: none; the name has to be the same in the case of the letters too). */
	TSpriteHandle *GetSprite(const wxString &name);
	/** How many bytes the sprites that others use take, and the ones that nobody else uses. */
	int GetUsedSize();
	int GetUnusedSize();
	/** The text lines of the debugger's "cache contents". */
	void PrintCacheContents(Std::list<wxString> &lines);
	/** Takes the sprite out (it is let go of; at 0 references the backend frees it). */
	bool RemoveFromCache(const wxString &name);
	/** Throws out the oldest unused sprites when they take more than the cache; true if it did. */
	bool UpdateCache();
	/** Lets go of all of the sprites. */
	void Clear();
	/** Puts the sprite in, with one reference more (nothing if a sprite of the name is there). */
	void AddToCache(const wxString &name, TSpriteHandle *sprite);

private:
	struct PathLess {
		bool operator()(const wxString &a, const wxString &b) const {
			return a.CmpNoCase(b) < 0;
		}
	};
	typedef Std::map<wxString, TSpriteHandle *, PathLess> Map;

	void removeEntry(Map::iterator entry);
	void eraseFromQueue(const wxString &name);

	Map _sprites;
	Std::list<wxString> _queue;   ///< the names, newest first (iterators of the map do not last)
	long long _usedSize = 0;
	long long _cacheSize = 0x2800000;
	long long _cacheLimitFifo = 0x1E00000;
	bool _cleared = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_SPRITE_CACHE_H
