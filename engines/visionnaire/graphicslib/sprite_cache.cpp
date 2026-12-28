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

#include "visionnaire/graphicslib/sprite_cache.h"

#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/graphicslib/spriteCache.cpp";

TSpriteCache::~TSpriteCache() {
	Clear();
}

void TSpriteCache::SetCacheSize(int megabytes) {
	if (megabytes <= 19) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded("Invalid cache size. Cache size set to minimum size of 20 MB.");

		_cacheSize = 20LL << 20;
		_cacheLimitFifo = 18LL << 20;
		return;
	}

	if (megabytes > 500) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded("Invalid cache size. Cache size set to maximum size of 500 MB.");

		_cacheSize = 500LL << 20;
		_cacheLimitFifo = 450LL << 20;
		return;
	}

	_cacheSize = static_cast<long long>(megabytes) << 20;

	long long limit = static_cast<int>(static_cast<double>(megabytes) * 0.9);

	if (limit <= 9)
		limit = 10;

	_cacheLimitFifo = limit << 20;
}

size_t TSpriteCache::GetSpriteCount() const {
	return _sprites.size();
}

// The place in the (case-insensitive) order is looked for, and then the name has to be the same in the case too.
TSpriteHandle *TSpriteCache::GetSprite(const wxString &name) {
	Map::iterator it = _sprites.lower_bound(name);

	if (it != _sprites.end() && name.Cmp(it->_key) == 0)
		return it->_value;

	return nullptr;
}

int TSpriteCache::GetUsedSize() {
	int size = 0;

	for (auto &entry : _sprites) {
		if (entry._value->GetRefCount() > 1)
			size += entry._value->GetMemorySize();
	}

	return size;
}

int TSpriteCache::GetUnusedSize() {
	int size = 0;

	for (auto &entry : _sprites) {
		if (entry._value->GetRefCount() == 1)
			size += entry._value->GetMemorySize();
	}

	return size;
}

static wxString number(long long value) {
	return wxString(Common::String::format("%lld", value));
}

// The sprites that nobody else uses, in the order of the queue, then the ones in use.
void TSpriteCache::PrintCacheContents(Std::list<wxString> &lines) {
	int unused = GetUnusedSize();

	lines.push_back(wxString("Total number of sprites in cache: ") + number(static_cast<long long>(_sprites.size())));
	lines.push_back(wxString(""));
	lines.push_back(wxString("Sprites which are not used anymore but still in cache:"));
	lines.push_back(wxString("Used: ") + number(unused >> 10) + wxString(" KB, Free: ") +
	                number((_cacheSize - unused) >> 10) + wxString(" KB"));

	for (const wxString &name : _queue) {
		const Map::iterator entry = _sprites.find(name);

		if (entry->_value->GetRefCount() == 1)
			lines.push_back(entry->_key + wxString(" (") + number(entry->_value->GetMemorySize() >> 10) + wxString(" KB)"));
	}

	lines.push_back(wxString(""));
	lines.push_back(wxString("Sprites which are currently used:"));

	int usedKb = 0;

	for (const wxString &name : _queue) {
		const Map::iterator entry = _sprites.find(name);

		if (entry->_value->GetRefCount() > 1)
			usedKb += entry->_value->GetMemorySize() >> 10;
	}

	lines.push_back(wxString("Used: ") + number(usedKb) + wxString(" KB"));

	for (const wxString &name : _queue) {
		const Map::iterator entry = _sprites.find(name);

		if (entry->_value->GetRefCount() > 1)
			lines.push_back(entry->_key + wxString(" (") + number(entry->_value->GetMemorySize() >> 10) + wxString(" KB)"));
	}
}

void TSpriteCache::eraseFromQueue(const wxString &name) {
	for (auto it = _queue.begin(); it != _queue.end(); ++it) {
		if (*it == name) {
			_queue.erase(it);
			return;
		}
	}
}

// The sprite loses the reference of the cache (the backend frees it at 0).
void TSpriteCache::removeEntry(Map::iterator entry) {
	TSpriteHandle *sprite = entry->_value;

	_usedSize -= sprite->GetMemorySize();
	sprite->Release();

	if (sprite->GetRefCount() == 0)
		graphics->OnSpriteHandleReleased(sprite);

	eraseFromQueue(entry->_key);
	_sprites.erase(entry);
}

bool TSpriteCache::RemoveFromCache(const wxString &name) {
	Map::iterator it = _sprites.lower_bound(name);

	if (it == _sprites.end() || name.CmpNoCase(it->_key) != 0)
		return false;

	removeEntry(it);
	return true;
}

// Nothing is done while the unused sprites take no more than the cache.
bool TSpriteCache::UpdateCache() {
	long long unused = GetUnusedSize();

	if (!(_cacheSize < unused))
		return false;

	x_assert(!_queue.empty(), "!m_vFifo.empty()", kSourceFile, 0xB3);

	if (_queue.empty())
		return false;

	int skipped = 1;
	Std::list<wxString>::iterator last = _queue.reverse_begin();

	while (unused > _cacheLimitFifo) {
		const Std::list<wxString>::iterator current = last--;
		Map::iterator entry = _sprites.find(*current);
		TSpriteHandle *sprite = entry->_value;

		if (!sprite) {
			x_assert(false, "false", kSourceFile, 0xCD);

			if (wxLog::loglevel > 0)
				wxLog::logexpanded("Cache contains empty entry!");

			_queue.erase(current);
			_sprites.erase(entry);
		} else if (sprite->GetRefCount() == 1) {
			_usedSize -= sprite->GetMemorySize();
			unused -= sprite->GetMemorySize();
			graphics->OnSpriteHandleReleased(sprite);
			_queue.erase(current);
			_sprites.erase(entry);
		} else {
			skipped++;
		}

		if (skipped >= static_cast<int>(_queue.size())) {
			x_assert(_cacheLimitFifo >= unused, "cacheSizeUnusedSprites <= m_cacheLimitFull", kSourceFile, 0xD6);
			return true;
		}
	}

	return true;
}

void TSpriteCache::Clear() {
	_cleared = true;

	if (_sprites.size() != 0)
		graphics->FinishDraw();

	for (auto &entry : _sprites) {
		if (entry._value)
			graphics->OnSpriteHandleReleased(entry._value);
	}

	_sprites.clear();
	_queue.clear();
}

void TSpriteCache::AddToCache(const wxString &name, TSpriteHandle *sprite) {
	Map::iterator it = _sprites.lower_bound(name);

	if (it != _sprites.end() && name.Cmp(it->_key) == 0)
		return;

	sprite->AddRef();

	if (_sprites.find(name) == _sprites.end()) {
		_sprites[name] = sprite;
		_queue.push_front(name);
		_usedSize += sprite->GetMemorySize();
	}
}

} // End of namespace Visionnaire
