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

#ifndef VISIONNAIRE_VSTABLES_TS_TEXT_H
#define VISIONNAIRE_VSTABLES_TS_TEXT_H

#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/t_signal_slot.h"

namespace Visionnaire {

/** How a text is output: with its speech (when there is one), or only the speech (a text for
 *  the player who has it on), or only the text. The value comes from the game's setting
 *  (kGameTextOutput; for the texts of objects kGameObjectTextOutput). Names are invented. */
enum class TextOutputEnum {
	kTextAndSpeech = 0,
	kSpeechOnly = 1,
	kTextOnly = 2
};

class TSText {
public:
	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);

	/** `active` is the record of the text, `data` the text object (TTText) it shows, `slot`
	 *  the sound manager (null: no speech), `speech`: whether the text can have speech. */
	TSText(const TVisObjRef &active, const TVisObjRef &data, TSignalSlot *slot, bool speech);
	virtual ~TSText();

	/** Takes the text object to show and starts showing it (as the game's text output setting
	 *  says). */
	virtual void SetText(const TVisObjRef &data);
	/** Makes the text from the text object. `balance` is the pan of the speech (-100...100). */
	virtual void SetTextIntern(TextOutputEnum mode, int balance);
	/** Ends the text: the speech stops and the record is reset. */
	virtual void ClearText();
	/** Goes on with the text that is left: shows the next part up to the next pause tag. */
	virtual void CalculateRestText();

	/** The text object. */
	TVisObjRef GetDataObject() const;
	/** The record of the text. */
	const TVisObjRef &GetTarget() const {
		return _active;
	}

	/** Goes on to the next part when the shown one has been shown long enough (or its speech has
	 *  ended). */
	void CalculateCurrentText();
	/** The player skips the part that is shown. */
	void SkipCurrentText();

	/** How long (ms) a text of this many characters is shown without speech. */
	static int GetPauseLength(unsigned long characters);

protected:
	/** A pause tag in the text is not valid: it is logged. */
	void InvalidTag();

	TVisObjRef _active;
	wxFileName _speechFile;
	bool _noSpeech;
	bool _speech;
	TTimer _timer;
	TVisObjRef _data;
	TSignalSlot *_slot;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_TS_TEXT_H
