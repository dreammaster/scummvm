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

#ifndef VISIONNAIRE_VSCOMMON_C_ANIMATION_H
#define VISIONNAIRE_VSCOMMON_C_ANIMATION_H

// An animation being played. TODO: 3D model and Spine animations are not implemented.

#include "common/std/vector.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TPictureIO;
class TSprite;

class TCAnimation {
public:
	TCAnimation(const TVisObjRef &active, const TVisObjRef &animation);
	virtual ~TCAnimation();

	/** Starts the animation: the loop count and direction from the data
	 *  (`reverse` flips it), at the data's position and the given scale. */
	virtual void Start(bool reverse, float scale);
	/** Whether the shown sprite can be released when it is replaced (it is not
	 *  needed again: the last loop of a sequential animation). */
	virtual bool CanRemoveCurrentSprite() const;
	/** Called after the sprite index changed; does nothing here. */
	virtual void NextSpriteSelected() const;
	/** The loops that are left (0 = endless). */
	virtual int GetAnimationLoops() const;
	/** Whether a random-loop animation waits between its loops (always). */
	virtual bool WaitBetweenLoops() const;

	void SetPaused(bool paused) {
		_paused = paused;
	}
	TVisObjRef GetDataObject() const {
		return _data;
	}
	/** The TSAnimation record that holds the running state. */
	const TVisObjRef &GetState() const {
		return _state;
	}

	void RefreshSprites();
	/** Starts loading the pictures; the first one only unless `all`. */
	void PreloadSprites(bool all);
	void RemoveSprites();

	/** Selects the first / next sprite of a pass (by direction and order) and
	 *  calls NextSpriteSelected(). */
	void FirstSprite();
	void NextSprite();
	/** Whether the pass through the sprites is over. */
	bool EofSprite() const;

	/** The pause of the current sprite (its own, if the data object lets
	 *  sprites have their own, else the animation's) in milliseconds, and how
	 *  far into it the animation is (0 to 1). */
	int GetCurrentPause() const;
	float GetPauseCompletion() const;
	/** Steps to the next sprite when the pause has run out (or `force`), handles
	 *  the end of a pass (loops, random waits, finishing) and sets the shown
	 *  sprite. */
	void SetCurrentSprite(bool force);

	TPictureIO *GetCurrentSprite() const {
		return _currentSprite;
	}
	int GetCurrentSpriteIndex() const;
	int GetCurrentSpriteIndexOrTick() const;
	int GetFrameCount() const;
	void SetPosition(const wxPoint &position, float scale);
	/** Where the current sprite is drawn: its position (mirrored sprites by the
	 *  animation's mirror offset) scaled by the scale and offset by the position. */
	wxPoint GetCurrentSpritePosition() const;
	long GetCalledTime() const;

	bool IsSpriteIndexValid() const;
	bool IsRandomOrder() const;
	bool IsLoopRandom() const;
	bool IsFinished() const;
	bool IsWaiting() const;
	bool IsEndless() const;
	bool IsMoveAnimation() const;
	bool IsSpriteAnimation() const {
		return true;
	}
	// TODO: always false until 3D model and Spine animations are implemented.
	bool IsModelAnimation() const {
		return false;
	}
	bool IsBonesAnimation() const {
		return false;
	}

protected:
	/** The pause (ms) the current sprite is shown for. */
	int currentPause() const;
	/** Starts the wait between two loops of a random-loop animation. */
	void startRandomWait();

	TVisObjRef _state;
	TVisObjRef _data;
	Std::vector<TPictureIO *> _sprites;
	TPictureIO *_currentSprite;
	bool _isOutfit;
	bool _paused;
	// A stopped animation is skipped by TGAnimation::ContinueAnimations().
	bool _stopped;
	TTimer _timer;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_C_ANIMATION_H
