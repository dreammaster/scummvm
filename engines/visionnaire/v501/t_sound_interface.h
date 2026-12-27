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

#ifndef VISIONNAIRE_V501_T_SOUND_INTERFACE_H
#define VISIONNAIRE_V501_T_SOUND_INTERFACE_H

// The part of the sound system that the rest of the engine talks to.

#include "common/std/list.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {
namespace V501 {

class TSoundInterface : public TSoundManager {
public:
	TSoundInterface();
	~TSoundInterface() override;

	/** Sounds are turned off (and Play() plays nothing), or on. */
	void DisableSounds(bool disable);

	/** Answers the sound messages (see t_signal_data.h): whether a file is playing, the volumes,
	 *  and plays and stops a file. */
	void Signal(const TSignalData &signal, TSignalData &result) override;

	/**
	 * Plays `file` with the volume and the balance (`loop`: again and again); the id of the sound that plays
	 * (-1: none).
	 */
	int Play(const wxFileName &file, int volume, int balance, bool loop, TSoundTypeEnum type, bool flag, int value);
	/** The background music stops (fades out, with `fade`). */
	void StopBackgroundMusic(bool fade);
	void KeepCurrentBackgroundMusic();
	void KeepCurrentBackgroundMusicIfSameAs(const wxFileName &file);

	/** Sets the volumes (percent; a volume above 100 is not changed). */
	void SetVolume(int music, int sound, int speech, int movie, int global);
	int GetMusicVolume() const {
		return _musicVolume;
	}
	int GetSoundVolume() const {
		return _soundVolume;
	}
	int GetSpeechVolume() const {
		return _speechVolume;
	}
	int GetMovieVolume() const {
		return _movieVolume;
	}
	int GetGlobalVolume() const {
		return _globalVolume;
	}
	/** `volume` (percent) of a sound of `type` with the volume of its kind. */
	int AdjustToGeneralVolume(int volume, TSoundTypeEnum type) const;

	// What the sound engine does (see the list above).
	virtual void Mute(bool mute);
	virtual void Continue(TSoundTypeEnum type);
	virtual void Pause(TSoundTypeEnum type);
	virtual void PauseAll();
	virtual void BusValuesUpdate();
	virtual void BusActivate(TVList *busses);
	virtual void ContinueAll();
	virtual void CleanUp();
	/** Stops the sound of `file`. */
	virtual void Stop(const wxFileName &file);
	// The sounds by their id (the id Play() gives); asked by the script commands.
	virtual bool Stop(int id);
	virtual bool TogglePause(int id);
	/** The id of the sound of `file` that plays (-1: none). */
	virtual int GetExistingSoundID(const wxFileName &file) const;
	virtual bool SetStats(int id, int volume, int balance, TSoundTypeEnum type, bool loop, int offset);
	virtual bool IsPlaying(int id) const;
	virtual bool IsPaused(int id) const;
	virtual int GetVolume(int id) const;
	virtual int GetBalance(int id) const;
	virtual int GetOffset(int id) const;
	virtual int GetDuration(int id) const;
	virtual bool IsLoop(int id) const;
	virtual wxString GetExistingSoundFromID(int id) const;
	virtual float GetSampleAvg(int id) const;
	virtual void PrintSounds(Std::list<wxString> &lines) const;
	/** Changes the volume and the balance of a sound that is playing, and its kind. */
	virtual void SetStats(const wxFileName &file, int volume, int balance, TSoundTypeEnum type, bool flag, int value);
	virtual bool IsPlaying(const wxFileName &file) const;
	virtual void FinishSoundFade();
	virtual void StartSoundFade(TFadeEnum fade, int milliseconds, bool flag);
	virtual void UpdateSoundFade(bool update);
	/** Keeps the sound of `file` loaded after it has played. */
	virtual void Keep(const wxFileName &file);
	virtual void Update();
	/** Whether the sound system works (a game without one has no speech). */
	virtual bool IsSoundSystemReady() const;
	/**
	 * `streamed`: the sound is kept when it is over and used again for the same file (the walking sound);
	 * `fadeIn`: it starts silently, to be faded in. See Play() for the others.
	 */
	virtual int PlaySound(const wxFileName &file, int volume, int balance, bool loop, bool streamed, bool fadeIn,
	                      TSoundTypeEnum type, int offset);
	/** The sound of `file` fades out. */
	virtual void FadeOut(const wxFileName &file);
	virtual void AdjustVolume(int music, int sound, int speech, int movie, int global);

	virtual void Play(const wxFileName &file);

protected:
	bool _disabled;
	bool _muted;
	int _soundFade;
	TTimer _timer;
	float _fadeDuration;
	wxFileName _backgroundMusic;
	int _soundVolume;
	int _musicVolume;
	int _speechVolume;
	int _movieVolume;
	int _globalVolume;
};

} // End of namespace V501
} // End of namespace Visionnaire

#endif // VISIONNAIRE_V501_T_SOUND_INTERFACE_H
