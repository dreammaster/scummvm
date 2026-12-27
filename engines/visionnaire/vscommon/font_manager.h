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

#ifndef VISIONNAIRE_VSCOMMON_FONT_MANAGER_H
#define VISIONNAIRE_VSCOMMON_FONT_MANAGER_H

#include "common/std/list.h"
#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

enum class TextAlignmentEnum { kLeft = 0, kRight = 1, kCenter = 2, kBoxLeft = 3, kBoxRight = 4, kBoxCenter = 5 };
class GLCharBuffer;
class TCFont;
struct TSignalData;

class TFontManager {
public:
	~TFontManager();

	void Initialize(TVList &fonts);

	// Looks a font up by its TVisObjRef's packed id, returning null on a miss.
	TCFont *GetFont(const TVisObjRef &font) const;
	// Null when no font is selected.
	TCFont *GetCurrentFont() const {
		return _currentFont;
	}
	void SetCurrentFont(const TVisObjRef &font);
	void SetCurrentFont(int &index);

	void PrintText(const wxString &text, TextAlignmentEnum alignment, const wxPoint &pos, float scale,
	               GLCharBuffer *buffer = nullptr);
	void PrintTextLines(const Std::list<wxString> &lines, const Std::vector<int> &lineWidths,
	                    TextAlignmentEnum alignment, const wxPoint &pos, float scale, bool wrap,
	                    Std::vector<GLCharBuffer *> *buffers);
	void GetTextDimension(const wxString &text, wxPoint &outSize) const;
	void GetTextDimension(const Std::list<wxString> &lines, wxPoint &outSize) const;
	int GetLineHeight() const;
	void PerformAutoLineBreak(const wxString &text, Std::list<wxString> &outLines);

	/** All the fonts (ShowFrame asks each one every frame whether its Freetype font has to be made again). */
	const Std::vector<TCFont *> &GetFonts() const {
		return _fonts;
	}

	int GetFontCount() const {
		return static_cast<int>(_fonts.size());
	}

	// re-splits every string in `texts` that doesn't already fit within `maxWidth`, replacing a single entry
	// with however many lines TCFont::SplitIntoLines() produces for it (an entry that already fits - 0 or 1
	// resulting lines - is left alone).
	void SplitTexts(Std::list<wxString> &texts, int maxWidth);

	void Signal(const TSignalData &signal, TSignalData &result);

private:
	Std::vector<TCFont *> _fonts;
	Std::unordered_map<int, TCFont *> _fontsById;
	TCFont *_currentFont = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_FONT_MANAGER_H
