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

#include "visionnaire/datastruct/t_sprite.h"

namespace Visionnaire {

TSprite::TSprite(const TSprite &other) {
	Set(other);
}

TSprite::TSprite(const wxFileName &path) {
	_path = path;
}

void TSprite::Set(const TSprite &other) {
	_position = other._position;
	_scale = other._scale;
	_path = other._path;
	_transparentColor = other._transparentColor;
	_transparencyMode = other._transparencyMode;
	_flags = other._flags;
	_pause = other._pause;
	_name = other._name;
}

bool TSprite::operator==(const TSprite &other) const {
	if (_transparencyMode != other._transparencyMode)
		return false;
	if (_transparencyMode == eTransparencyMode::kColorKey && _transparentColor != other._transparentColor)
		return false;
	if (_pause != other._pause)
		return false;
	if (!(_path == other._path))
		return false;
	if (_position != other._position)
		return false;
	if (IsMirrored() != other.IsMirrored())
		return false;
	return _name == other._name;
}

bool TSprite::CmpReloadNeeded(const TSprite &other) const {
	wxFileName thisPath = _path;
	wxFileName otherPath = other._path;
	if (thisPath.GetFullPath().Cmp(otherPath.GetFullPath()) != 0)
		return true;
	if (_transparencyMode != other._transparencyMode)
		return true;
	if (_transparencyMode == eTransparencyMode::kColorKey && _transparentColor != other._transparentColor)
		return true;
	return false;
}

void TSprite::Clear() {
	_position = wxPoint();
	_scale = 100.0f;
	_path = TCharHolder();
	_transparencyMode = eTransparencyMode::kAlpha;
	_transparentColor = 0;
	_flags = 0;
	_pause = -1;
	_name = "";
}

// The sprite as a Lua table constructor, which SetFromLuaString() reads back.
wxString TSprite::ToLuaString() const {
	const char *transparency = "eTransparencyUndefined";

	switch (_transparencyMode) {
	case eTransparencyMode::kAlpha:
		transparency = "eTransparencyAlpha";
		break;
	case eTransparencyMode::kNone:
		transparency = "eTransparencyNone";
		break;
	case eTransparencyMode::kColorKey:
		transparency = "eTransparencyColorKey";
		break;
	default:
		break;
	}

	return Common::String::format("{path='%s',position={x=%d,y=%d},transparency=%s,transpcolor=%d,pause=%d}", _path.mb_str(),
		_position.x, _position.y, transparency, static_cast<int>(_transparentColor), static_cast<int>(_pause));
}

bool TSprite::IsTransparencyEqual(const TSprite &other) const {
	if (other._transparencyMode == eTransparencyMode::kAny)
		return true;
	if (other._transparencyMode == eTransparencyMode::kColorKey)
		return _transparentColor == other._transparentColor;
	return _transparencyMode == other._transparencyMode;
}

} // End of namespace Visionnaire
