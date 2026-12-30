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

#include "visionnaire/vsplayer/tg_text.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/textGame.cpp";

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

Std::vector<TGText *> *TGText::s_runningTexts = nullptr;
TTimer *TGText::s_stopTime = nullptr;
wxString *TGText::HookFunctionText = nullptr;
wxString *TGText::HookFunctionRender = nullptr;
wxString *TGText::HookFunctionSetTextPosition = nullptr;
wxString *TGText::EventHandlerTextStopped = nullptr;
wxString *TGText::EventHandlerTextStarted = nullptr;

TGText::TGText(const TVisObjRef &active, const TVisObjRef &object)
	: TSText(active, object, g_pGameControl->GetSoundManager(), true) {
	_positionSet = false;
	_stopped = false;
	_placed = false;
	_speaker = nullptr;
	_owner = nullptr;
}

// A new text is listed with the running ones.
TGText::TGText(const TVisObjRef &active, const TVisObjRef &object, TGCharacter *character, const TVisObjRef &text,
               TextAlignmentEnum alignment, const TVisObjRef &font, const wxPoint &pos, bool background,
               bool speech)
	: TSText(active, object, g_pGameControl->GetSoundManager(), speech) {
	_positionSet = false;
	_stopped = false;
	_placed = false;
	_speaker = nullptr;
	_owner = nullptr;

	// the record is named as the text object
	_active.SetName(_data.GetName());

	SetTextIntern(character, text, alignment, font, pos, background);

	s_runningTexts->push_back(this);
}

TGText::~TGText() {
	Std::vector<TGText *>::iterator running = Common::find(s_runningTexts->begin(), s_runningTexts->end(), this);

	if (running != s_runningTexts->end())
		s_runningTexts->erase(running);

	NotifyOwnerTextFinished();

	for (GLCharBuffer *buffer : _buffers)
		delete buffer;

	if (_active.GetBool(kTextActive))
		TextStopped();

	TSText::ClearText();

	if (_speaker) {
		_speaker->StopTalkAnim();
		_speaker = nullptr;
		_active.ClearLink(kTextOwner, true);
	}

	NotifyOwnerTextFinished();

	// the record goes with the text
	_active.Remove();
}

void TGText::NotifyOwnerTextFinished() {
	if (_owner) {
		_owner->TextFinished(this);
		_owner = nullptr;
	}
}

void TGText::SetOwner(TManagedObject *owner) {
	_owner = owner;
}

// Only the owner that has the text can let go of it.
void TGText::DetachOwner(TManagedObject *owner) {
	if (_owner != owner) {
		x_assert(false, "false", kSourceFile, 0x76);
		return;
	}

	_owner = nullptr;
}

TGCharacter *TGText::GetSpeaker() const {
	return _speaker;
}

// The pan of the speaker's sound: -100 at the left edge of the screen to 100 at the right edge, scaled by the
// game's setting (kSpeakerSoundPanFactor, percent).
int TGText::CalculateSpeakerSoundBalance(TGCharacter *character) {
	if (!character)
		return 0;

	int factor = _active.GetVisionaire()->GetGame().GetInt(kSpeakerSoundPanFactor);
	TGScene *scene = gameControl()->GetScene();
	int scrollX = scene->GetScrollPos().x;
	const wxSize &visible = gameControl()->GetScene()->GetVisibleSize();
	float halfWidth = (float)((double)visible.width / 200.0);
	int x = character->GetPosition().x - scrollX;
	float onScreen = 0.0f;

	if (x >= 0)
		onScreen = (float)MIN(x, visible.width);

	int pan = (int)((double)(onScreen / halfWidth) - 100.0);

	return (int)((double)pan * ((double)factor / 100.0));
}

void TGText::RestartTalkAnimations(const TVisObjRef &scene) {
	for (TGText *text : *s_runningTexts) {
		TGCharacter *speaker = text->_speaker;

		if (speaker && !speaker->IsWalking() && speaker->GetRef().GetLink(kCharacterScene) == scene)
			speaker->StartTalkAnim();
	}
}

void TGText::StopRunningTexts() {
	for (TGText *text : *s_runningTexts)
		text->_stopped = true;

	s_stopTime->SetTime();
}

void TGText::ContinueStoppedTexts() {
	for (TGText *text : *s_runningTexts) {
		if (!text->_stopped)
			continue;

		if (text->_speaker && !text->_speaker->IsWalking())
			text->_speaker->StartTalkAnim();

		text->_stopped = false;
		text->_timer.AdjustTimer(s_stopTime->GetTime());
	}
}

void TGText::ContinueStoppedText() {
	if (_speaker && !_speaker->IsWalking())
		_speaker->StartTalkAnim();

	_stopped = false;
	_timer.AdjustTimer(s_stopTime->GetTime());
}

void TGText::Save() {
	TTimer elapsed = _timer;

	if (_stopped)
		elapsed.AdjustTimer(s_stopTime->GetTime());

	_active.SetValue(kTextTimeElapsed, (int)elapsed.GetTime(), TSendEventEnum::kSendEvent);
}

// The text goes on from the time it had been shown.
void TGText::Load() {
	_placed = false;
	_stopped = false;
	_timer.SetTime();
	_timer.AdjustTimer(-_active.GetInt(kTextTimeElapsed));

	TVisObjRef speaker = _active.GetLink(kTextOwner);

	if (speaker.IsEmpty() || speaker.GetId()[3] != 0)
		_speaker = nullptr;
	else
		_speaker = gameControl()->GetCharacterPointer(speaker);

	SplitText();
}

// The scripts are told that the text starts.
void TGText::TextStarted() {
	if (EventHandlerTextStarted->IsEmpty())
		return;

	LuaDebugName("TextStartedHook");
	LuaExecuteEventHandler(Common::String((const char *)EventHandlerTextStarted->mb_str()), _active);
}

void TGText::TextStopped() {
	if (EventHandlerTextStopped->IsEmpty())
		return;

	LuaDebugName("TextStoppedHook");
	LuaExecuteEventHandler(Common::String((const char *)EventHandlerTextStopped->mb_str()), _active);
}

// The speaker's font (or the given one), where it is, the pan of its speech, and the speaker starts talking
// (unless it is walking and the text is a background one).
void TGText::SetTextIntern(TGCharacter *character, const TVisObjRef &text, TextAlignmentEnum alignment,
                           const TVisObjRef &font, const wxPoint &pos, bool background) {
	int balance = 0;

	if (character) {
		_active.SetLink(kTextFont, character->GetRef().GetLink(kCharacterFont), true);
		balance = CalculateSpeakerSoundBalance(character);
	} else {
		_active.SetLink(kTextFont, font, true);
		_active.SetValue(kTextPosition, pos, TSendEventEnum::kNoEvent);
	}

	// the output setting of the game; the texts of the game's other tables have their own
	TVisObjRef game = _active.GetVisionaire()->GetGame();
	int mode = game.GetInt(kGameTextOutput);

	if (!text.IsEmpty() && text.GetId()[3] != 0)
		mode = game.GetInt(kGameObjectTextOutput);

	TSText::SetTextIntern((TextOutputEnum)mode, balance);

	_stopped = false;
	_active.SetValue(kTextBackground, background, TSendEventEnum::kSendEvent);
	_active.SetValue(kTextAlignment, (int)alignment, TSendEventEnum::kSendEvent);
	_speaker = character;

	if (character)
		_active.SetLink(kTextOwner, character->GetRef(), true);
	else if (!text.IsEmpty())
		_active.SetLink(kTextOwner, text, true);
	else
		_active.ClearLink(kTextOwner, true);

	if (!_active.GetBool(kTextActive))
		return;

	TextStarted();

	if (!_speaker)
		return;

	bool walking = _speaker->IsWalking();
	bool skeleton = _speaker->IsSpineAnimation();

	// a speaker that is walking goes on walking when the text is a background one
	if (walking && !skeleton && background)
		return;

	if (!skeleton)
		_speaker->StopWalking(true);

	_speaker->StartTalkAnim();
}

void TGText::SetText(const TVisObjRef &active, TGCharacter *character, const TVisObjRef &text,
                     TextAlignmentEnum alignment, const TVisObjRef &font, const wxPoint &pos, bool background) {
	_active = active;
	SetTextIntern(character, text, alignment, font, pos, background);
}

void TGText::ClearText() {
	if (_active.GetBool(kTextActive))
		TextStopped();

	TSText::ClearText();

	if (_speaker) {
		_speaker->StopTalkAnim();
		_speaker = nullptr;
		_active.ClearLink(kTextOwner, true);
	}

	NotifyOwnerTextFinished();
}

// When the scripts registered a function for the hook "text" (RegisterHookFunctionText), it is called with the
// text's record and the string it returns is the part of the text to show.
void TGText::CalculateRestText() {
	TSText::CalculateRestText();
	_placed = false;

	if (!HookFunctionText->IsEmpty()) {
		TArgument record;
		TArgument result;

		record.Set(_active);
		result.SetType(TArgType::kString);

		Std::vector<TArgument *> arguments = {&record};
		Std::vector<TArgument *> results = {&result};

		LuaDebugName("TextTextHook");

		if (LuaExecuteFunction(Common::String(HookFunctionText->mb_str()), arguments, results))
			_active.SetValue(kTextCurrentText, result.GetString(), TSendEventEnum::kSendEvent);
	}

	if (!_active.GetStr(kTextCurrentText).IsEmpty())
		SplitText();
}

// The part of the text that is shown is cut in lines that fit the screen ('<' is a line break in a text), and
// the lines are measured.
void TGText::SplitText() {
	_lines.clear();
	_lineWidths.clear();

	g_pGameControl->GetFontManager()->SetCurrentFont(_active.GetLink(kTextFont));

	wxString text = _active.GetStr(kTextCurrentText);

	text.Replace("<br/>", "\n", true);
	g_pGameControl->GetFontManager()->PerformAutoLineBreak(text, _lines);

	for (const wxString &line : _lines) {
		wxPoint size;

		g_pGameControl->GetFontManager()->GetTextDimension(line, size);
		_lineWidths.push_back(size.x);
	}
}

// The script's position hook ("TextPositionHook", with the text's record: a true answer means the script has set
// the position and nothing more is done).
void TGText::CalculateTextPos() {
	if (!HookFunctionSetTextPosition->IsEmpty()) {
		TArgument record;
		TArgument result;

		record.Set(_active);
		result.SetType(TArgType::kBool);

		Std::vector<TArgument *> arguments = {&record};
		Std::vector<TArgument *> results = {&result};

		LuaDebugName("TextPositionHook");

		if (LuaExecuteFunction(Common::String(HookFunctionSetTextPosition->mb_str()), arguments, results) &&
		        result.GetBool())
			return;
	}

	if (!_speaker || !g_pGameControl)
		return;

	_placed = true;

	wxRect sprite = _speaker->GetCurrentSpriteRect();

	g_pGameControl->GetFontManager()->SetCurrentFont(_active.GetLink(kTextFont));

	wxPoint size;

	g_pGameControl->GetFontManager()->GetTextDimension(_lines, size);

	wxRect area;
	TGScene *scene = gameControl()->GetScene();

	if (_active.GetBool(kTextBackground)) {
		area = scene->GetWorktopArea();
	} else {
		const wxPoint &scroll = scene->GetScrollPos();
		const wxSize &visible = scene->GetVisibleSize();

		area.x = scroll.x;
		area.y = scroll.y;
		area.width = visible.width;
		area.height = visible.height;
	}

	wxRect lines;

	if (sprite.GetTop() - size.y < 0) {
		// no room above the speaker
		int toLeft = sprite.GetLeft() - area.GetLeft();
		int toRight = area.GetRight() - sprite.GetRight();

		lines.x = (toLeft > toRight) ? sprite.GetLeft() - size.x : sprite.GetRight();
		lines.width = size.x;
		lines.y = sprite.GetTop();
	} else {
		lines.x = sprite.GetLeft() + sprite.GetWidth() / 2 - size.x / 2;
		lines.width = size.x;
		lines.y = sprite.GetTop() - size.y;
	}

	lines.height = size.y;

	// inside the area
	wxPoint position = *_active.GetPoint(kTextPosition);

	if (lines.GetLeft() < area.GetLeft())
		position.x = area.GetLeft();
	else if (lines.GetRight() > area.GetRight())
		position.x = area.GetRight() - size.x;
	else
		position.x = lines.GetLeft();

	if (lines.GetTop() < area.GetTop())
		position.y = area.GetTop();
	else if (lines.GetBottom() > area.GetBottom())
		position.y = area.GetBottom() - size.y;
	else
		position.y = lines.GetTop();

	position.x += size.x / 2;
	_active.SetValue(kTextPosition, position, TSendEventEnum::kNoEvent);
}

// The scripts' drawing hook ("TextRenderHook", with the text's record, the lines, their widths, the position,
// the alignment and the alpha; a true answer means the script has drawn the text).
void TGText::Draw(float scale) {
	if (_stopped)
		return;

	g_pGameControl->GetFontManager()->SetCurrentFont(_active.GetLink(kTextFont));

	if (_active.GetStr(kTextCurrentText).IsEmpty())
		return;

	float alpha = scale;
	bool zoom = false;

	if (_speaker) {
		// (only in the scene that is shown)
		if (!(_speaker->GetRef().GetLink(kCharacterScene) == gameControl()->GetScene()->GetRef()))
			return;

		if (_speaker->IsWalking() || !_placed)
			CalculateTextPos();

		alpha = _speaker->GetAlpha();
	} else {
		CalculateTextPos();
		zoom = true;
	}

	bool drawnByScript = false;

	if (!HookFunctionRender->IsEmpty()) {
		TArgument record;
		TArgument textLines;
		TArgument widths;
		TArgument position;
		TArgument alignment;
		TArgument alphaArgument;
		TArgument result;
		Std::vector<TCharHolder> lines;

		for (const wxString &line : _lines)
			lines.push_back(TCharHolder(line.wc_str()));

		record.Set(_active);
		textLines.Set(lines);
		widths.Set(_lineWidths);
		position.Set(*_active.GetPoint(kTextPosition));
		alignment.Set(_active.GetInt(kTextAlignment));
		alphaArgument.Set(static_cast<double>(alpha));
		result.SetType(TArgType::kBool);

		Std::vector<TArgument *> arguments = {&record, &textLines, &widths, &position, &alignment, &alphaArgument};
		Std::vector<TArgument *> results = {&result};

		LuaDebugName("TextRenderHook");
		drawnByScript = LuaExecuteFunction(Common::String(HookFunctionRender->mb_str()), arguments, results) &&
		                result.GetBool();
	}

	if (zoom)
		TCFont::ZoomText = true;

	// the lines are printed with automatic breaks unless the position comes from the data
	if (!drawnByScript) {
		g_pGameControl->GetFontManager()->PrintTextLines(_lines, _lineWidths, (TextAlignmentEnum)_active.GetInt(kTextAlignment),
		        *_active.GetPoint(kTextPosition), alpha, !_positionSet, &_buffers);
	}

	if (zoom)
		TCFont::ZoomText = false;
}

void TGText::RegisterEventHandlerTextStarted(const wxString &name) {
	*EventHandlerTextStarted = name;
}

void TGText::RegisterEventHandlerTextStopped(const wxString &name) {
	*EventHandlerTextStopped = name;
}

wxString TGText::GetEventHandlerTextStarted() {
	return *EventHandlerTextStarted;
}

wxString TGText::GetEventHandlerTextStopped() {
	return *EventHandlerTextStopped;
}

void TGText::RegisterHookFunctionSetTextPosition(const wxString &name) {
	*HookFunctionSetTextPosition = name;
}

void TGText::RegisterHookFunctionRender(const wxString &name) {
	*HookFunctionRender = name;
}

void TGText::RegisterHookFunctionText(const wxString &name) {
	*HookFunctionText = name;
}

void TGText::initStatics() {
	TGText::s_stopTime = new TTimer();
	TGText::HookFunctionRender = new wxString();
	TGText::EventHandlerTextStarted = new wxString();
	TGText::EventHandlerTextStopped = new wxString();
	TGText::HookFunctionSetTextPosition = new wxString();
	TGText::HookFunctionText = new wxString();
	TGText::s_runningTexts = new Std::vector<TGText *>();
}

void TGText::deinitStatics() {
	delete TGText::s_runningTexts;
	TGText::s_runningTexts = nullptr;
	delete TGText::HookFunctionText;
	TGText::HookFunctionText = nullptr;
	delete TGText::HookFunctionSetTextPosition;
	TGText::HookFunctionSetTextPosition = nullptr;
	delete TGText::EventHandlerTextStopped;
	TGText::EventHandlerTextStopped = nullptr;
	delete TGText::EventHandlerTextStarted;
	TGText::EventHandlerTextStarted = nullptr;
	delete TGText::HookFunctionRender;
	TGText::HookFunctionRender = nullptr;
	delete TGText::s_stopTime;
	TGText::s_stopTime = nullptr;
}

} // End of namespace Visionnaire
