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

#ifndef VISIONNAIRE_VSCOMMON_C_FONT_H
#define VISIONNAIRE_VSCOMMON_C_FONT_H

// A font of the game, owned by TFontManager. It is one of three things

#include "common/std/list.h"
#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/freetype_font.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/font_manager.h"

namespace Visionnaire {

class TFontManager;

class GLCharBuffer {
public:
	~GLCharBuffer();
};

/** One letter of a font of a picture (0x18 bytes in the map of the font). */
struct TLetter {
	uint32 _char = 0;
	wxRect _rect;
	signed char _advance = 0;
	signed char _offsetX = 0;
	signed char _offsetY = 0;
};

class TCFont : public TEventHandlerInterface {
public:
	/** Set while a text is printed that is not tied to a character (TGText::Draw()): the text
	 *  is zoomed with the scene. */
	static bool ZoomText;

	TCFont(TVisObjRef &font, TFontManager *manager);
	virtual ~TCFont();

	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;

	/** The font object that this font was made from. */
	const TVisObjRef &GetFontObject() const {
		return _font;
	}

	/** Called every frame by ShowFrame: makes the Freetype font again when it has to be. */
	void CheckFreetypeFont();

	/** How far the letter `c` moves the next one (the first letter of the font when there is none for `c`). */
	int GetCharWidth(uint32 c) const;
	/** The spacing between the letter `previous` and `current`: the font's letter spacing, or minus the value of the kerning
	 *  of the pair; a kerning that has `previous` alone takes the place of both. */
	int GetCharSpacing(uint32 current, uint32 previous) const;
	/** The height of a line with the spacing between lines. */
	int GetLineHeight() const;
	TLetter GetLetter(uint32 c) const;
	/** The x where a text of the width `textWidth` starts if `x` is the point it is aligned to (see TextAlignmentEnum;
	 *  `boxWidth` is the width of the box for the alignments 3 to 5). */
	int GetTextStartPos(TextAlignmentEnum alignment, int x, int textWidth, int boxWidth);

	void GetTextDimension(const wxString &text, wxPoint &outSize) const;
	void GetTextDimension(const Std::list<wxString> &lines, wxPoint &outSize) const;
	/** Cuts `text` into lines of at most `maxWidth` (-1: only where the text has a new line), at the last space before. */
	void SplitIntoLines(const wxString &text, Std::list<wxString> &outLines, int maxWidth);
	/** SplitIntoLines() with the width of the font's line (kFontLineWidth) when the font breaks lines (kFontAutoLineBreak). */
	void PerformAutoLineBreak(const wxString &text, Std::list<wxString> &outLines);
	/** Draws `text` with `pos` as the point it is aligned to; `alpha` how opaque; `color` -1: the colour the font has. A font
	 *  that stands for another passes it on, with its own colour. */
	void PrintText(const wxString &text, TextAlignmentEnum alignment, const wxPoint &pos, float alpha, int color,
	               GLCharBuffer *buffer);
	/** Draws the lines (`lineWidths` are their widths, from GetTextDimension()), one below the other. With `wrap` (and the
	 *  text matrix on) the text is moved inside the screen. */
	void PrintTextLines(const Std::list<wxString> &lines, const Std::vector<int> &lineWidths,
	                    TextAlignmentEnum alignment, const wxPoint &pos, float alpha, int color, bool wrap,
	                    Std::vector<GLCharBuffer *> *buffers);
	/** Loads the picture of a font of a picture and puts its letters, with the transparent edges taken off, into one
	 *  picture 512 pixels wide (an atlas); the letters get their place in it. Done once. */
	void EnsureSpriteLoaded();

private:
	/** The font object has TrueType font data: makes `_freetype` from it. */
	void createFreetypeFont(const TVisObjRef &font);
	/** Reads the letters, their spacing and the kerning of a font of a picture. */
	void loadPictureFont(const TVisObjRef &font);
	void loadKerning(const TVisObjRef &font);
	/** The spacing between two letters of a font of a picture (as SplitIntoLines() and GetTextDimension() have it: the
	 *  pair first, then the previous letter alone). */
	int spacingBetween(uint32 current, uint32 previous) const;
	/** The width of `c` in a font of a picture. */
	int letterAdvance(uint32 c) const;

	TVisObjRef _font;
	TFreetypeFont *_freetype;
	TVisObjRef _base;
	TVisObjRef _fontCopy;
	TPictureIO _picture;
	Std::map<uint32, TLetter> _letters;   // (ordered: its first letter stands in for a missing one)
	Std::vector<wxRect> _letterRects;
	Std::vector<wxRect> _atlasRects;
	//         of each letter in the texture here)
	mutable int _letterSpacing;
	int _lineHeight;
	int _atlasHeight = 0;
	Std::unordered_map<int, int> _kerning;
	TFontManager *_manager;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_C_FONT_H
