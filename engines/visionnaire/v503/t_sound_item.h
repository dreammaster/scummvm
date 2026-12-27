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

#ifndef VISIONNAIRE_V503_T_SOUND_ITEM_H
#define VISIONNAIRE_V503_T_SOUND_ITEM_H

// One sound of the sound engine.

#include "visionnaire/v503/t_sound_interface.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {
namespace V503 {

class TSoundItem {
public:
	TSoundItem() = default;
	virtual ~TSoundItem() {
	}

	virtual void Play() = 0;
	virtual void Stop() = 0;
	virtual void UpdateVolume() = 0;
	virtual void ResetVolume() = 0;
	virtual void ScaleVolume(float factor) = 0;
	virtual int GetVolume() const = 0;
	virtual int GetPan() const = 0;
	virtual bool IsPlaying() const = 0;
	virtual int GetOffset() const = 0;
	virtual int GetDuration() const = 0;
	virtual float GetSampleAvg() const = 0;
	virtual bool IsLoop() const = 0;
	virtual void Pause() = 0;

	wxString _name;
	int _id = 0;
	bool _paused = false;
	bool _stopped = false;
	bool _streamed = false;
	bool _dead = false;
	TSoundTypeEnum _type = TSoundTypeEnum::kMusic;

	// Night of the Rabbit: the fade of the sound (TSoundFFMPEG::Update goes through it, FadeSound() and FadeAll() start it).
	int _fadeElapsed = 0;
	int _fadeDuration = 0;
	float _fadeFrom = 0.0f;
	float _fadeTo = 0.0f;
	bool _fading = false;
	bool _fadeKeep = false;
};

} // End of namespace V503
} // End of namespace Visionnaire

#endif // VISIONNAIRE_V503_T_SOUND_ITEM_H
