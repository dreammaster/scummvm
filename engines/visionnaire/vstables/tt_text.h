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

#ifndef VISIONNAIRE_VSTABLES_TT_TEXT_H
#define VISIONNAIRE_VSTABLES_TT_TEXT_H

#include "visionnaire/datastruct/type_grp.h"

#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TVisionaire;

class TTText : public TVisObjRef {
public:
	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	static wxString GetNameInList(const TVisionaireObject *object);

	TTText() = default;
	explicit TTText(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	/** The text / speech language: the id of a Languages-table object (any
	 *  other reference is ignored). */
	static void SetLanguage(const TVisObjRef &language);
	static int GetLanguageId() {
		return s_languageId;
	}
	/** No language is set, as at the start. */
	static void ResetLanguage() {
		s_languageId = s_speechLanguageId = -1;
	}
	static void SetSpeechLanguage(const TVisObjRef &language);
	static int GetSpeechLanguageId() {
		return s_speechLanguageId;
	}

	/** The entry for the current text language (an empty one if the text has
	 *  none; asserted against for an empty reference). */
	const TTextLanguage &GetTextLanguage() const;
	/** The entry for a language id. */
	const TTextLanguage &GetTextLanguage(int languageId) const;
	/** The same, appending an empty entry for the language if there is none. */
	TTextLanguage &GetTextLanguageOrCreate(int languageId);
	/** The text in the current language. */
	wxString GetTextString() const;
	/** The text in the current language and the audio file of the speech
	 *  language (or of the text language if there is none). */
	void GetTextProperties(wxString &text, wxFileName &audioFile) const;

	/** Replaces the value placeholders of a text: `<v=name>` and `<vi=name>` by
	 *  the integer, `<vs=name>` by the string of the Value object of that name
	 *  ('?' if there is none). False if a placeholder is malformed. */
	static bool ReplaceValues(wxString &text, TVisionaire *visionaire);
	static void SetStaticTexts(const wxString &comment);
	static void ShowIdInTextNames(bool show) {
		s_showIdInTextNames = show;
	}

private:
	static int s_languageId;
	static int s_speechLanguageId;
	static wxString *s_comment;
	static bool s_showIdInTextNames;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_TT_TEXT_H
