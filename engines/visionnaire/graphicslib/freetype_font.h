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

#ifndef VISIONNAIRE_GRAPHICSLIB_FREETYPE_FONT_H
#define VISIONNAIRE_GRAPHICSLIB_FREETYPE_FONT_H

// TFreetypeFont: a TrueType or OpenType font made with FreeType, as TCFont uses it for the fonts of the game
// that have a font file (Chinese, Korean and Arabic).

#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"

struct FT_FaceRec_;
struct hb_font_t;

namespace Visionnaire {

class GLCharBuffer;
class TSpriteHandle;

class TFreetypeFont {
public:
	/** One glyph of the font (the original keeps them in a HashMap<int, Character>, by the index of the glyph). */
	struct Character {
		int _advance = 0; // The width of the glyph in pixels
		int _bearingX = 0;      // how far the bitmap is from the pen, to the right
		int _bearingY = 0;      // how far the top of the bitmap is above the baseline
		int _width = 0;         // the bitmap of the glyph
		int _height = 0;
		TSpriteHandle *_sprite = nullptr;  // the glyph as white with the coverage as alpha (null: nothing to draw)
		int _borderLeft = 0;    // the bitmap of the outline: its place relative to the glyph
		int _borderTop = 0;
		int _borderWidth = 0;
		int _borderHeight = 0;
		TSpriteHandle *_borderSprite = nullptr;
	};

	TFreetypeFont();
	virtual ~TFreetypeFont();

	/** Makes the font from a file: the size in pixels, the colour, an outline (its size and colour) and a shadow (its offset).
	 *  False when the file cannot be made a font. */
	bool CreateFont(const wxString &path, float size, int color, bool border, float borderSize, int borderColor,
	                bool shadow, const wxPoint &shadowOffset);
	/** The glyph for a code point (made when it is not there yet). */
	Character *GetChar(unsigned int code);
	/** The width in pixels of a UTF-8 string. */
	int StringLength(const Common::String &utf8);
	/** Called every frame: starts a new glyph texture when the one in use is full (the sprites of the glyphs have no such limit). */
	void CheckFillRate();

	/** Draws `utf8` at (`x`, `y`), `scale` times as big (the top of the line is `y`). `firstLetter` and `lastLetter` (the
	 *  game passes -1 for both) are the first and the last character to draw. `buffer` and `flag` are for the GL batches. */
	void RenderString(float x, float y, const Common::String &utf8, float scale, int firstLetter, int lastLetter,
	                  GLCharBuffer *buffer, bool flag);

	int _lineHeight = 30;
	float _alpha = 1.0f;
	int _color = 0xFFFFFF;
	int _previousColor = 0;
	int _letterSpacing = 0;
	bool _spacingFlag = false;

	/** The letter spacing (the 2017 build's TCFont sets it when the font object says so; the 2019 one measures "abc" first). */
	void SetSpacing(int spacing) {
		_letterSpacing = spacing;
	}

	/** Stops the highest glyph made so far from being raised, which fixes the top of the lines. */
	void LockHeight() {
		_heightLocked = true;
	}

	/** The bytes of a font file (kept for every font that names it). */
	struct FontFile;

private:
	/** A glyph placed on a line: where its pen is. */
	struct Placed {
		Character *character;
		float x;
		float y;
	};

	/** The glyph of an index of the face (the character itself in the 2017 build), made and kept. */
	Character *glyph(unsigned int index);
	/** Put the glyphs of the string in `placed`: shaped with HarfBuzz (2019 build), or one character after the other (2017 build). */
	void layoutShaped(float x, float y, const Common::String &utf8, float scale, int firstLetter, int lastLetter,
	                  Std::vector<Placed> &placed);
	void layoutPlain(float x, float y, const Common::String &utf8, float scale, int firstLetter, int lastLetter,
	                 Std::vector<Placed> &placed);
	/** The width of a character as the strings count it (the space and the tab are the font's own). */
	int advanceOf(unsigned int code);
	void clear();

	FontFile *_file = nullptr;
	FT_FaceRec_ *_face = nullptr;
	hb_font_t *_shaper = nullptr;  // HarfBuzz's font for the face (hb_ft_font_create), only in the 2019 build
	bool _shaping = true;      // the 2019 build's text path (see the top); set from g_engineBuild
	bool _heightLocked = false;
	bool _valid = false;
	int _size = 0;
	bool _border = false;
	bool _shadow = false;
	float _borderSize = 0.0f;
	int _borderColor = 0;
	int _shadowX = 0;
	int _shadowY = 0;
	int _maxBearingY = 0;
	Character _space;          // the space and the tab have no glyph: only an advance
	Character _tab;
	Character _unknown;
	Std::unordered_map<unsigned int, Character> _glyphs;   // (pointers to its values must stay valid)
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_FREETYPE_FONT_H
