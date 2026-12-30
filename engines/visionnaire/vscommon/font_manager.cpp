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

#include "visionnaire/vscommon/font_manager.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/utils/t_signal_data.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"

namespace Visionnaire {

TFontManager::~TFontManager() {
	for (TCFont *font : _fonts)
		delete font;
}

void TFontManager::Initialize(TVList &fonts) {
	for (TVisionaireObject *obj : fonts) {
		TVisObjRef ref(obj);
		TCFont *font = new TCFont(ref, this);
		_fonts.push_back(font);
		_fontsById[PackVisId(obj->GetId())] = font;
	}
}

TCFont *TFontManager::GetFont(const TVisObjRef &font) const {
	auto it = _fontsById.find(PackVisId(font.GetId()));
	return it != _fontsById.end() ? it->_value : nullptr;
}

void TFontManager::SetCurrentFont(const TVisObjRef &font) {
	auto it = _fontsById.find(PackVisId(font.GetId()));
	_currentFont = it != _fontsById.end() ? it->_value : nullptr;
}

void TFontManager::SetCurrentFont(int &index) {
	if (_fonts.empty()) {
		_currentFont = nullptr;
		return;
	}
	int count = static_cast<int>(_fonts.size());
	if (index < 0)
		index = count - 1;
	else if (index >= count)
		index %= count;
	_currentFont = _fonts[index];
}

void TFontManager::PrintText(const wxString &text, TextAlignmentEnum alignment, const wxPoint &pos, float scale,
                             GLCharBuffer *buffer) {
	if (_currentFont != nullptr && !text.IsEmpty())
		_currentFont->PrintText(text, alignment, pos, scale, -1, buffer);
}

void TFontManager::PrintTextLines(const Std::list<wxString> &lines, const Std::vector<int> &lineWidths,
                                  TextAlignmentEnum alignment, const wxPoint &pos, float scale, bool wrap,
                                  Std::vector<GLCharBuffer *> *buffers) {
	if (_currentFont != nullptr)
		_currentFont->PrintTextLines(lines, lineWidths, alignment, pos, scale, -1, wrap, buffers);
}

void TFontManager::GetTextDimension(const wxString &text, wxPoint &outSize) const {
	if (_currentFont != nullptr)
		_currentFont->GetTextDimension(text, outSize);
	else
		outSize = wxPoint();
}

void TFontManager::GetTextDimension(const Std::list<wxString> &lines, wxPoint &outSize) const {
	if (_currentFont != nullptr)
		_currentFont->GetTextDimension(lines, outSize);
	else
		outSize = wxPoint();
}

int TFontManager::GetLineHeight() const {
	return _currentFont != nullptr ? _currentFont->GetLineHeight() : 0;
}

void TFontManager::PerformAutoLineBreak(const wxString &text, Std::list<wxString> &outLines) {
	if (_currentFont != nullptr)
		_currentFont->PerformAutoLineBreak(text, outLines);
}

void TFontManager::SplitTexts(Std::list<wxString> &texts, int maxWidth) {
	if (_currentFont == nullptr)
		return;
	for (auto it = texts.begin(); it != texts.end();) {
		Std::list<wxString> lines;
		_currentFont->SplitIntoLines(*it, lines, maxWidth);
		if (lines.size() <= 1) {
			++it;
			continue;
		}
		it = texts.erase(it);
		for (const wxString &line : lines)
			texts.insert(it, line);
	}
}

void TFontManager::Signal(const TSignalData &signal, TSignalData &result) {
	result = TSignalData{};
	if (signal.type == kSignalPrintText) {
		result.type = kSignalPrintText;
		if (_currentFont != nullptr && !signal.text.IsEmpty())
			_currentFont->PrintText(signal.text, TextAlignmentEnum::kCenter, signal.point, 1.0f, -1, nullptr);
	} else if (signal.type == kSignalPrintTextLines) {
		result.type = kSignalPrintTextLines;
		// Looks the font up by an already-packed id, not via a TVisObjRef's own GetId() - distinct from
		// SetCurrentFont(const TVisObjRef&) above.
		auto it = _fontsById.find(signal.fontId);
		_currentFont = it != _fontsById.end() ? it->_value : nullptr;

		// The script function set with system.subtitleHook gets the text and answers the text that is printed
		// (when it runs; else the text stays).
		wxString text = signal.text;

		if (_currentFont != nullptr && !subtitleHook->empty()) {
			TArgument textArgument;
			TArgument answer;

			textArgument.Set(signal.text);

			Std::vector<TArgument *> arguments;
			Std::vector<TArgument *> results;

			arguments.push_back(&textArgument);
			results.push_back(&answer);

			if (LuaExecuteFunction(*subtitleHook, arguments, results))
				text = answer.GetString();
		}

		Std::list<wxString> lines;
		Std::vector<int> lineWidths;
		wxStringTokenizer tok(text, '\n');
		while (tok.HasMoreTokens()) {
			wxString line = tok.GetNextToken();
			lines.push_back(line);
			wxPoint dim;
			if (_currentFont != nullptr)
				_currentFont->GetTextDimension(line, dim);
			else
				dim = wxPoint();
			lineWidths.push_back(dim.x);
		}

		if (_currentFont != nullptr) {
			bool savedMatrices = matricesActive;
			matricesActive = false;
			_currentFont->PrintTextLines(lines, lineWidths, TextAlignmentEnum::kCenter, signal.point, 1.0f, -1, true,
			                             nullptr);
			matricesActive = savedMatrices;
		}
	}
}

} // End of namespace Visionnaire
