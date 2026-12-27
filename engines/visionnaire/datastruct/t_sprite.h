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

#ifndef VISIONNAIRE_DATASTRUCT_T_SPRITE_H
#define VISIONNAIRE_DATASTRUCT_T_SPRITE_H

#include <cstdint>

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

enum class eTransparencyMode {
	kNone = 0,
	kColorKey = 1,
	kAlpha = 2,
	// Used as an "any mode matches" wildcard by that one method.
	kAny = -1,
};

class TSprite {
public:
	TSprite() = default;
	TSprite(const TSprite &other);
	explicit TSprite(const wxFileName &path);
	virtual ~TSprite() = default;

	TSprite &operator=(const TSprite &other) {
		Set(other);
		return *this;
	}

	// Copies everything except _imageWidth/_imageHeight - see the class comment above.
	void Set(const TSprite &other);

	bool operator==(const TSprite &other) const;
	// True if the path differs, or the transparency mode differs, or (kColorKey mode only) the transparent color
	// differs - position/mirrored/pause/name never trigger a reload.
	bool CmpReloadNeeded(const TSprite &other) const;
	// Resets everything Clear() conceptually "owns" back to default.
	void Clear();

	// The sprite as the text of a Lua table constructor
	// (`{path='...',position={x=,y=},transparency=eTransparency...,transpcolor=,pause=}`), and the reading of
	// such a text (see t_sprite.cpp for its quirk).
	wxString ToLuaString() const;
	bool SetFromLuaString(const wxString &value);

	// _name's own wxString conversion/ assignment - a separate display name from _path.
	wxString GetName() const {
		return _name;
	}
	void SetName(const TCharHolder &value) {
		_name = value;
	}
	TCharHolder &GetNameNonConst() {
		return _name;
	}

	void SetImageSize(int width, int height) {
		_imageWidth = width;
		_imageHeight = height;
	}
	int GetWidth() const {
		return _imageWidth;
	}
	int GetHeight() const {
		return _imageHeight;
	}
	// The actual displayed size, i.e. the raw image dimension scaled by GetSize()'s percentage.
	float GetSizedWidth() const {
		return static_cast<float>(_imageWidth) * _scale / 100.0f;
	}
	float GetSizedHeight() const {
		return static_cast<float>(_imageHeight) * _scale / 100.0f;
	}

	bool IsEmpty() const {
		return !_path.IsOk();
	}
	wxPoint GetPosition() const {
		return _position;
	}
	// Always updates the position; only updates the scale when it's above exactly 0.0.
	void SetPosition(const wxPoint &pos, float scale) {
		_position = pos;
		if (scale > 0.0f)
			_scale = scale;
	}
	// Despite the name, this returns the scale PERCENTAGE (a float), not a wxSize.
	float GetSize() const {
		return _scale;
	}

	void SetTransparency(eTransparencyMode mode, unsigned int color) {
		_transparencyMode = mode;
		if (mode == eTransparencyMode::kColorKey)
			_transparentColor = color;
	}
	eTransparencyMode GetTransparency() const {
		return _transparencyMode;
	}
	// Always switches to kColorKey mode as a side effect.
	void SetTransparentColor(const unsigned int &color) {
		_transparencyMode = eTransparencyMode::kColorKey;
		_transparentColor = color;
	}
	unsigned int GetTransparentColor() const {
		return _transparentColor;
	}
	// Asymmetric - only `other`'s mode is inspected. other.GetTransparency()==kAny always matches;
	// other.GetTransparency()==kColorKey compares only the transparent colors (regardless of this sprite's own
	// mode); any other mode compares this->GetTransparency() == other.GetTransparency() directly.
	bool IsTransparencyEqual(const TSprite &other) const;

	wxFileName GetPath() const {
		return _path;
	}
	TCharHolder &GetPathNonConst() {
		return _path;
	}
	void SetPath(const TCharHolder &value) {
		_path = value;
	}

	bool IsMirrored() const {
		return (_flags & kMirroredFlag) != 0;
	}
	void SetMirrored(bool mirrored) {
		if (mirrored)
			_flags |= kMirroredFlag;
		else
			_flags &= static_cast<std::uint8_t>(~kMirroredFlag);
	}

	// Bit 0 of the flags byte: the picture is a loaded image, with an alpha channel in memory.
	bool IsLoadedImage() const {
		return (_flags & kLoadedImageFlag) != 0;
	}
	void SetLoadedImage() {
		_flags |= kLoadedImageFlag;
	}

	// Stored as a 16-bit value, sign-extended back to int by GetPause().
	void SetPause(int value) {
		_pause = static_cast<short>(value);
	}
	int GetPause() const {
		return _pause;
	}

private:
	static constexpr std::uint8_t kLoadedImageFlag = 0x01;
	static constexpr std::uint8_t kMirroredFlag = 0x02;

	TCharHolder _name;
	int _imageWidth = 0;
	int _imageHeight = 0;
	wxPoint _position;
	unsigned int _transparentColor = 0;
	TCharHolder _path;
	std::uint8_t _flags = 0;
	eTransparencyMode _transparencyMode = eTransparencyMode::kAlpha;
	float _scale = 100.0f;
	short _pause = -1;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_T_SPRITE_H
