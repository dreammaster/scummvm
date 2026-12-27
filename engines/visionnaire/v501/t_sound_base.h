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

#ifndef VISIONNAIRE_V501_T_SOUND_BASE_H
#define VISIONNAIRE_V501_T_SOUND_BASE_H

// The part of the sound engine that does not depend on how a sound is played: the list of the sounds
// (TSoundItem), pausing, muting, stopping and asking them by id or by file, and the fades.

#include "common/std/list.h"
#include "visionnaire/v501/t_sound_interface.h"
#include "visionnaire/v501/t_sound_item.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {
namespace V501 {

class TSoundBase : public TSoundInterface {
public:
	TSoundBase();
	~TSoundBase() override;

	void Mute(bool mute) override;
	void Continue(TSoundTypeEnum type) override;
	void Pause(TSoundTypeEnum type) override;
	void ContinueAll() override;
	void PauseAll() override;
	void CleanUp() override;
	void Stop(const wxFileName &file) override;
	bool Stop(int id) override;
	bool TogglePause(int id) override;
	int GetExistingSoundID(const wxFileName &file) const override;
	wxString GetExistingSoundFromID(int id) const override;
	void SetStats(const wxFileName &file, int volume, int balance, TSoundTypeEnum type, bool loop,
	              int offset) override;
	bool SetStats(int id, int volume, int balance, TSoundTypeEnum type, bool loop, int offset) override;
	bool IsPlaying(const wxFileName &file) const override;
	bool IsPlaying(int id) const override;
	bool IsPaused(int id) const override;
	int GetVolume(int id) const override;
	int GetBalance(int id) const override;
	int GetOffset(int id) const override;
	int GetDuration(int id) const override;
	float GetSampleAvg(int id) const override;
	bool IsLoop(int id) const override;
	/** TODO: audio busses are not implemented. */
	void BusActivate(TVList *busses) override;
	void BusValuesUpdate() override;
	void FinishSoundFade() override;
	void StartSoundFade(TFadeEnum fade, int milliseconds, bool markExisting) override;
	void UpdateSoundFade(bool finish) override;
	void PrintSounds(Std::list<wxString> &lines) const override;
	void Keep(const wxFileName &file) override;
	void FadeOut(const wxFileName &file) override;

	virtual bool SetStats(TSoundItem *item, int volume, int balance, TSoundTypeEnum type, bool loop, int offset) = 0;

	/** The sounds. */
	const Std::list<TSoundItem *> &GetList() const {
		return _items;
	}
	/** The name of a kind of fade ("Fade In" ...). */
	wxString GetFadeTypeAsString(TFadeEnum fade) const;

protected:
	/** The sound of the file (without what follows a '#'; any case), null when there is none that is not dead or stopped. */
	TSoundItem *GetSoundItem(const wxString &file) const;
	/** The sound with the id, null when there is none that is not dead or stopped. */
	TSoundItem *GetSoundItem(int id) const;
	/** A sound that is stopped and kept (streamed) for the same file. */
	TSoundItem *GetFreeSoundItem(const wxString &file) const;
	/** Stops the sound and lets it go. */
	void DeleteSoundItem(TSoundItem *item);
	/** The new sounds of a fade begin to play. */
	void StartFadeInSounds();
	/** The sounds that go with a fade are stopped and let go. */
	void StopFadeOutSounds();
	/** The fade is over for the new sounds: at their own volume. */
	void FinishFadeIn();

	Std::list<TSoundItem *> _items;
	mutable wxCriticalSection _lock;

private:
	/** The end of a fade (the sounds are not locked here): the ones that go are let go, the new ones play, and the
	 *  states are cleared. */
	void finishFade(bool startNew);
	void startNewSounds();
	void clearFadeStates();
	void removeFadeOutSounds();
};

} // End of namespace V501
} // End of namespace Visionnaire

#endif // VISIONNAIRE_V501_T_SOUND_BASE_H
