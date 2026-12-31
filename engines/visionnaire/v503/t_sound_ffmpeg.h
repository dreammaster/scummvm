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

#ifndef VISIONNAIRE_V503_T_SOUND_FFMPEG_H
#define VISIONNAIRE_V503_T_SOUND_FFMPEG_H

// The sound engine of the player. The original plays with OpenAL and decodes with FFmpeg in a thread of its own; here
// ScummVM's mixer plays the sounds (t_sound_streams.cpp), and Update() is called for each frame.

#include "common/std/vector.h"
#include "visionnaire/v503/t_sound_base.h"
#include "visionnaire/soundengine/t_sound_stream.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {
namespace V503 {

class TFFMPEGSoundItem : public TSoundItem {
public:
	TFFMPEGSoundItem() = default;
	~TFFMPEGSoundItem() override;

	void Play() override;
	void Stop() override;
	void UpdateVolume() override;
	void ResetVolume() override;
	void ScaleVolume(float factor) override;
	int GetVolume() const override;
	int GetPan() const override;
	bool IsPlaying() const override;
	int GetOffset() const override;
	int GetDuration() const override;
	float GetSampleAvg() const override;
	bool IsLoop() const override;
	void Pause() override;

	TSoundStream *_stream = nullptr;
	float _decibels = 0.0f;
	float _percent = 100.0f;
	float _pan = 0.0f;
	float _scale = 1.0f;
	float _busFactor = 1.0f;    // the general volume of its kind / 100, times _mixerGain
	float _mixerGain = 1.0f;    // what the settings of its mixer busses add
	int _offset = 0;
};

class TSoundFFMPEG : public TSoundBase {
public:
	TSoundFFMPEG();
	~TSoundFFMPEG() override;

	void Update() override;
	bool IsSoundSystemReady() const override;
	/**
	 * `streamed`: the sound is kept when it is over and used again for the same file; `fadeInMs`: it begins
	 * silent and fades in in that time.
	 */
	int PlaySound(const wxFileName &file, const TVisObjRef &bus, int volume, int balance, bool loop, bool streamed, int fadeInMs,
	              TSoundTypeEnum type, int offset) override;
	void FadeSound(int id, int milliseconds, int decibels, bool keep) override;
	void AdjustVolume(int music, int sound, int speech, int movie, int global) override;
	bool SetStats(TSoundItem *item, int volume, int balance, TSoundTypeEnum type, bool loop, int offset) override;

	using TSoundBase::SetStats;

	/** The volume (0 to 1) of the whole engine, from the global volume (and the movies). */
	float GetListenerVolume() const {
		return _listenerVolume;
	}
	/** The next id of a sound. */
	static int GetNextUniqueId();
	/** The volume (percent) as the engine takes it, and the balance (-100 to 100) as -1 to 1. */
	float ConvertVolume(int volume) const;
	float ConvertBalance(int balance) const;

protected:
	/** What the backend makes of a file: the stream of its sound (null: the file cannot be played). */
	virtual TSoundStream *CreateStream(const wxFileName &file, bool loop, TSoundTypeEnum type);
	/** The backend changes the volume of the whole engine. */
	virtual void ApplyListenerVolume(float volume);

private:
	void updateFinishedStreams();
	void updateStreamEnded();
	/** The factor of the bus of a kind of sound (the general volume of the kind / 100). */
	float busFactorOf(TSoundTypeEnum type) const;

	int _movieBase;
	float _adjustedMovieVolume;
	int _globalBase;
	float _adjustedGlobalVolume;
	float _listenerVolume = 0.0f;
	Std::vector<TSoundStream *> _finishedStreams;
};

} // End of namespace V503
} // End of namespace Visionnaire

#endif // VISIONNAIRE_V503_T_SOUND_FFMPEG_H
