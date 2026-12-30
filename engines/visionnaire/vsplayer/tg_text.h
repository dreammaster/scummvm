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

#ifndef VISIONNAIRE_VSPLAYER_TG_TEXT_H
#define VISIONNAIRE_VSPLAYER_TG_TEXT_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vstables/ts_text.h"

namespace Visionnaire {

class GLCharBuffer;
class TGCharacter;
class TManagedObject;

class TGText : public TSText {
public:
	/** A text that is made from the record `active` and the text object `object` (the other
	 *  constructor's own parts are set by THText). */
	TGText(const TVisObjRef &active, const TVisObjRef &object);
	/** A text spoken by `character` (null: a text at `pos`) from the text object `text`;
	 *  `font` is the font of a text without a speaker, `background`: shown in the whole scene
	 *  (not just the part that is in view), `speech`: whether it can have speech. */
	TGText(const TVisObjRef &active, const TVisObjRef &object, TGCharacter *character, const TVisObjRef &text,
	       TextAlignmentEnum alignment, const TVisObjRef &font, const wxPoint &pos, bool background, bool speech);
	~TGText() override;

	using TSText::SetText;
	using TSText::SetTextIntern;
	/** Makes the text again from another record. */
	void SetText(const TVisObjRef &active, TGCharacter *character, const TVisObjRef &text, TextAlignmentEnum alignment,
	             const TVisObjRef &font, const wxPoint &pos, bool background);
	/** Makes the text for the speaker (or the position): the speaker's font and the pan of
	 *  its speech, the speaker's talking animation. */
	void SetTextIntern(TGCharacter *character, const TVisObjRef &text, TextAlignmentEnum alignment,
	                   const TVisObjRef &font, const wxPoint &pos, bool background);
	/** Ends the text: the speaker stops talking and the owner is told. */
	void ClearText() override;
	/** The next part of the text (the script's text hook can change it); it is cut in lines. */
	void CalculateRestText() override;

	/** Draws the lines of the shown part (`scale` is for a text without a speaker). */
	void Draw(float scale);
	/** Saves how long the text has been shown. */
	void Save();
	/** Restores the text from a loaded game: the time it has been shown, its speaker. */
	void Load();

	TGCharacter *GetSpeaker() const;
	/** The text tells `owner` when it is over (instead of the owner it has). */
	void SetOwner(TManagedObject *owner);
	TManagedObject *GetOwner() const {
		return _owner;
	}
	void DetachOwner(TManagedObject *owner);

	/** The pan (-100...100, scaled by the game's setting) of the sound of a speaker, from where
	 *  it is on the screen. */
	int CalculateSpeakerSoundBalance(TGCharacter *character);
	/** Stops this text with the game that was stopped. */
	void ContinueStoppedText();

	/** The texts of this scene's characters talk again (when the characters are not walking). */
	static void RestartTalkAnimations(const TVisObjRef &scene);
	/** The game stops (a menu): all showing texts are stopped. */
	static void StopRunningTexts();
	/** The game goes on: all texts that were stopped go on. */
	static void ContinueStoppedTexts();

	// The registered names of the Lua functions the scripts hook into the text with.
	static void RegisterEventHandlerTextStarted(const wxString &name);
	static void RegisterEventHandlerTextStopped(const wxString &name);
	static wxString GetEventHandlerTextStarted();
	static wxString GetEventHandlerTextStopped();
	static void RegisterHookFunctionSetTextPosition(const wxString &name);
	static void RegisterHookFunctionRender(const wxString &name);
	static void RegisterHookFunctionText(const wxString &name);

protected:
	/** Tells the owner that the text is over (once). */
	void NotifyOwnerTextFinished();

	bool _positionSet;
	Std::list<wxString> _lines;
	Std::vector<int> _lineWidths;
	Std::vector<GLCharBuffer *> _buffers;
	bool _stopped;
	bool _placed;
	TGCharacter *_speaker;
	TManagedObject *_owner;

private:
	/** The text starts: the scripts are told. */
	void TextStarted();
	/** The text is over: the scripts are told. */
	void TextStopped();
	/** Cuts the shown part into lines that fit the screen and measures them. */
	void SplitText();
	/** Puts the lines next to the speaker (above it, or beside it when there is not room above),
	 *  inside the part of the scene that is shown. */
	void CalculateTextPos();

	static Std::vector<TGText *> *s_runningTexts;
	static TTimer *s_stopTime;
	static wxString *HookFunctionText;
	static wxString *HookFunctionRender;
	static wxString *HookFunctionSetTextPosition;
	static wxString *EventHandlerTextStopped;
	static wxString *EventHandlerTextStarted;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_TEXT_H
