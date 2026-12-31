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

#ifndef VISIONNAIRE_SOUNDENGINE_T_SOUND_MANAGER_H
#define VISIONNAIRE_SOUNDENGINE_T_SOUND_MANAGER_H

// The sound system as the engine sees it.

#include "common/std/list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/t_signal_slot.h"

namespace Visionnaire {

// The kinds of sound (what volume they play with). Named by the volume they are adjusted with: 0 the music (the background music
// of a scene, THScene), 1 the sounds (of the action parts and the frame sounds of TGAnimation), 2 the speech, 3 the sounds again
// (the walking sound of TGCharacter), 4 the movies, 5 the global volume.
enum class TSoundTypeEnum {
	kMusic = 0,
	kSound = 1,
	kSpeech = 2,
	kSound2 = 3,
	kMovie = 4,
	kGlobal = 5
};

// How a sound is faded by the sound engine of 5.0.1 (StartSoundFade()): the new sounds fade in, the old ones
// out, or both one after the other, or the old ones out while the new ones come in (a new background music,
// THScene).
enum class TFadeEnum {
	kNone = 0,
	kIn = 1,
	kOut = 2,
	kInAndOut = 3,
	kToNew = 4,
	kKeep = 10
};

class TSoundManager : public TSignalSlot {
public:
	~TSoundManager() override {}

	virtual void DisableSounds(bool /*disable*/) {}
	virtual void SetVolume(int /*music*/, int /*sound*/, int /*speech*/, int /*movie*/, int /*global*/) {}
	virtual int GetMusicVolume() const { return 100; }
	virtual int GetSoundVolume() const { return 100; }
	virtual int GetSpeechVolume() const { return 100; }
	virtual int GetMovieVolume() const { return 100; }
	virtual int GetGlobalVolume() const { return 100; }

	/** Play() of 5.0.1: `flag`: for the music, the same music goes on (and is kept) and another one fades the old one out. */
	virtual int Play(const wxFileName &/*file*/, int /*volume*/, int /*balance*/, bool /*loop*/, TSoundTypeEnum /*type*/,
	                 bool /*flag*/, int /*value*/) { return -1; }
	/** Play() of 5.0.3 and later: on the audio bus `bus`, the volume in decibels, `fadeMs` to fade in. */
	virtual int Play(const wxFileName &/*file*/, const TVisObjRef &/*bus*/, int /*volume*/, int /*balance*/, bool /*loop*/,
	                 TSoundTypeEnum /*type*/, int /*fadeMs*/, int /*offset*/) { return -1; }
	virtual void Play(const wxFileName &/*file*/) {}
	virtual void StopBackgroundMusic(bool /*fade*/) {}

	virtual void Mute(bool /*mute*/) {}
	virtual void Continue(TSoundTypeEnum /*type*/) {}
	virtual void Pause(TSoundTypeEnum /*type*/) {}
	virtual void ContinueAll() {}
	virtual void PauseAll() {}
	virtual void CleanUp() {}
	virtual void BusValuesUpdate() {}
	virtual void BusActivate(TVList */*busses*/) {}
	/** (5.0.3 and later) The mixer busses of the game data, and the fades of the audio busses. */
	virtual void LoadMixers(const TVisObjRef &/*game*/) {}
	virtual void FadeInBus(const TVisObjRef &/*bus*/, int /*curve*/, int /*milliseconds*/) {}
	virtual void FadeOutBus(const TVisObjRef &/*bus*/, int /*curve*/, int /*milliseconds*/) {}
	virtual void Stop(const wxFileName &/*file*/) {}
	virtual bool Stop(int /*id*/) { return false; }
	virtual bool TogglePause(int /*id*/) { return false; }
	virtual int GetExistingSoundID(const wxFileName &/*file*/) const { return -1; }
	virtual bool SetStats(int /*id*/, int /*volume*/, int /*balance*/, TSoundTypeEnum /*type*/, bool /*loop*/, int /*offset*/) { return false; }
	virtual void SetStats(const wxFileName &/*file*/, int /*volume*/, int /*balance*/, TSoundTypeEnum /*type*/, bool /*flag*/,
	                      int /*value*/) {}
	virtual bool IsPlaying(int /*id*/) const { return false; }
	virtual bool IsPlaying(const wxFileName &/*file*/) const { return false; }
	virtual bool IsPaused(int /*id*/) const { return false; }
	virtual int GetVolume(int /*id*/) const { return 0; }
	virtual int GetBalance(int /*id*/) const { return 0; }
	virtual int GetOffset(int /*id*/) const { return 0; }
	virtual int GetDuration(int /*id*/) const { return 0; }
	virtual bool IsLoop(int /*id*/) const { return false; }
	virtual wxString GetExistingSoundFromID(int /*id*/) const { return wxString(); }
	virtual float GetSampleAvg(int /*id*/) const { return 0.0f; }
	virtual void PrintSounds(Std::list<wxString> &/*lines*/) const {}
	virtual void Update() {}
	virtual bool IsSoundSystemReady() const { return false; }
	virtual void AdjustVolume(int /*music*/, int /*sound*/, int /*speech*/, int /*movie*/, int /*global*/) {}

	// 5.0.1 only: the fade of all sounds, and sounds kept loaded
	virtual void KeepCurrentBackgroundMusic() {}
	virtual void KeepCurrentBackgroundMusicIfSameAs(const wxFileName &/*file*/) {}
	virtual void FinishSoundFade() {}
	virtual void StartSoundFade(TFadeEnum /*fade*/, int /*milliseconds*/, bool /*flag*/) {}
	virtual void UpdateSoundFade(bool /*update*/) {}
	virtual void Keep(const wxFileName &/*file*/) {}
	virtual void FadeOut(const wxFileName &/*file*/) {}
	virtual int AdjustToGeneralVolume(int volume, TSoundTypeEnum /*type*/) const { return volume; }

	// 5.0.3 and later: the fades of single sounds
	virtual void FadeSound(int /*id*/, int /*milliseconds*/, int /*decibels*/, bool /*keep*/) {}
	virtual void FadeAll(int /*milliseconds*/, int /*percent*/) {}
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_T_SOUND_MANAGER_H
