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

#ifndef VISIONNAIRE_UTILS_T_SIGNAL_DATA_H
#define VISIONNAIRE_UTILS_T_SIGNAL_DATA_H

// Generic message struct passed through TMasterControl::Signal (and presumably other Signal() overrides across
// the engine).

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

constexpr int kSignalGameEvent = 0x1011;     // dispatched to TMasterControl::Update() (pure virtual, TGameControl overrides it)
constexpr int kSignalDrawInterfaces = 0x2001;
constexpr int kSignalDraw = 0x2002;
constexpr int kSignalLoadingProgress = 0x100;
// TFontManager::Signal's two recognized types - print a single line of `text` at `point`, or split `text` on
// '\n' and print each resulting line via PrintTextLines(), respectively.
constexpr int kSignalPrintText = 0x2003;
constexpr int kSignalPrintTextLines = 0x2004;
// The signals TSText sends to the sound manager (TSignalSlot) for the speech of a text (ts_text.cpp).
constexpr int kSignalSoundIsPlaying = 0x1000;    // value != 0: the file is still playing
constexpr int kSignalSoundFlag = 0x1001;         // value: a flag of the sound system (not used by the texts)
constexpr int kSignalSoundMute = 0x1002;         // value != 0: all sounds are muted (no answer)
constexpr int kSignalSoundsDisabled = 0x1003;    // value != 0: the player has sounds (and speech) turned off
constexpr int kSignalMusicVolume = 0x1004;       // value: the volume of the music (percent)
constexpr int kSignalSpeechVolume = 0x1005;      // value: the volume of the speech (what to play it with)
constexpr int kSignalMovieVolume = 0x1006;       // value: the volume of the movies
constexpr int kSignalGlobalVolume = 0x1007;      // value: the volume of everything
constexpr int kSignalSoundPlay = 0x1008;         // file; value: the volume, value2: the balance,
// value3: != 0 to loop, value4: the kind of sound (TSoundTypeEnum; 2 for the speech)
constexpr int kSignalSoundStop = 0x100F;         // the file stops
constexpr int kSignalSoundFade = 0x1010;         // value != 0: the fades go on (answers as kSignalSoundSystemReady)
constexpr int kSignalSoundSystemReady = 0x1012;  // value != 0: the sound system works (speech can be played)

struct TSignalData {
	int type = 0;
	int unknown1 = 0;
	int unknown2 = 0;
	int unknown3 = 0;
	int unknown4 = 0;
	int loadingCurrent = 0;
	int loadingTotal = 0;
	// kSignalPrintText/kSignalPrintTextLines fields: the text to print (single-line for kSignalPrintText,
	// '\n'-delimited for kSignalPrintTextLines), the screen position to print it at, and (kSignalPrintTextLines
	// only) a raw packed font id (see PackVisId()) to select the font by first.
	wxString text;
	wxPoint point;
	int fontId = 0;
	// The speech signals (above): the file, and a result or arguments.
	wxString speechFile;
	int value = -1;
	int value2 = -1;
	int value3 = -1;
	int value4 = -1;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_T_SIGNAL_DATA_H
