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

#include "visionnaire/vscommon/c_animation.h"

#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// TODO: 3D model and Spine animations are not implemented.
TCAnimation::TCAnimation(const TVisObjRef &active, const TVisObjRef &animation)
	: _state(active), _data(animation), _currentSprite(nullptr), _isOutfit(false), _paused(false), _stopped(true) {
	_state.SetName(_data.GetName());

	TVisObjRef parent = _data.GetParent();
	if (parent.GetId()[3] == 0x11) {
		_isOutfit = true;
	}

	Std::vector<TSprite> sprites;
	_data.GetSprites(kAnimationSprites, sprites);
	for (const TSprite &sprite : sprites)
		_sprites.push_back(new TPictureIO(sprite, _isOutfit));
}

TCAnimation::~TCAnimation() {
	for (TPictureIO *sprite : _sprites)
		delete sprite;
	_sprites.clear();

	_state.Remove();
}

// The wait before the next loop of a random-loop animation: 5 to 20 seconds.
void TCAnimation::startRandomWait() {
	_state.SetValue(kAnimationCurrentSpriteIndex, -1, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationWaitingTime, static_cast<int>(g_engine->getRandomNumber(14999)) + 5000, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationWaiting, true, TSendEventEnum::kNoEvent);
}

void TCAnimation::Start(bool reverse, float scale) {
	int loops = _data.GetInt(kAnimationNumberOfLoops);

	if (loops < 0) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded("The animation '%s' (id: %d) has a negative loop count (%d)",
			                   _data.GetName().mb_str(), _data.GetObjectPointer()->GetId24(), loops);
		loops = 0;
	}

	_state.SetValue(kAnimationLoops, loops, TSendEventEnum::kNoEvent);
	_state.SetValue(kPlayOppositeDirection, (_data.GetInt(kAnimationReplay) == 1) != reverse, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationCurrentPosition, *_data.GetPoint(kAnimationPosition), TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationSize, scale, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationCurrentSpriteIndex, -1, TSendEventEnum::kNoEvent);

	_currentSprite = nullptr;
	_stopped = false;
	_state.SetValue(kAnimationActive, true, TSendEventEnum::kNoEvent);

	if (_data.GetBool(kAnimationLoopRandom)) {
		_state.SetValue(kAnimationWaitingTime, static_cast<int>(g_engine->getRandomNumber(14999)) + 5000, TSendEventEnum::kNoEvent);
		_state.SetValue(kAnimationWaiting, true, TSendEventEnum::kNoEvent);
	} else {
		_state.SetValue(kAnimationWaiting, false, TSendEventEnum::kNoEvent);
	}

	_state.SetValue(kFrameCount, 0, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationFirstFrame, 1, TSendEventEnum::kNoEvent);
	_state.SetValue(kAnimationLastFrame, (int)_sprites.size(), TSendEventEnum::kNoEvent);

	_timer.SetTime();
}

bool TCAnimation::CanRemoveCurrentSprite() const {
	if (!_currentSprite)
		return false;
	if (GetAnimationLoops() != 1)
		return false;
	if (_state.GetInt(kAnimationCurrentSpriteIndex) == -1)
		return false;
	return _data.GetInt(kAnimationReplay) != 2;
}

void TCAnimation::NextSpriteSelected() const {
}

int TCAnimation::GetAnimationLoops() const {
	return _state.GetInt(kAnimationLoops);
}

bool TCAnimation::WaitBetweenLoops() const {
	return true;
}

void TCAnimation::RefreshSprites() {
	for (TPictureIO *sprite : _sprites)
		sprite->RefreshSprite(false);
}

// Each picture gets a priority (the first one only, as 999, when not all of them are wanted) and is handed to
// the preloader.
void TCAnimation::PreloadSprites(bool all) {
	if (_sprites.empty())
		return;

	if (all) {
		int priority = 0;
		for (TPictureIO *sprite : _sprites) {
			sprite->SetPreloadPriority(priority++);
			graphics->GetPreloadedPicManager()->PreloadPicture(sprite);
		}
	} else {
		for (TPictureIO *sprite : _sprites) {
			sprite->SetPreloadPriority(999);
			graphics->GetPreloadedPicManager()->PreloadPicture(sprite);
		}
	}
}

void TCAnimation::RemoveSprites() {
	for (TPictureIO *sprite : _sprites)
		sprite->RemoveSprite();
}

void TCAnimation::FirstSprite() {
	int first = _state.GetInt(kAnimationFirstFrame);
	int last = _state.GetInt(kAnimationLastFrame);
	int lower = (last <= first) ? last : first;
	int index;

	if (_data.GetInt(kAnimationReplay) == 2) {
		// random order
		index = -1;
		if (!_sprites.empty()) {
			index += last;
			if (last != lower)
				index = lower + static_cast<int>(g_engine->getRandomNumber(last - lower - 1)) - 1;
		}
		_state.SetValue(kFrameCount, 0, TSendEventEnum::kNoEvent);
	} else {
		index = last - 1;
		if (!_state.GetBool(kPlayOppositeDirection))
			index = lower - 1;
	}

	if (index < 0)
		index = -1;
	_state.SetValue(kAnimationCurrentSpriteIndex, index, TSendEventEnum::kNoEvent);

	NextSpriteSelected();
}

void TCAnimation::NextSprite() {
	int current = _state.GetInt(kAnimationCurrentSpriteIndex);
	int index;

	if (_data.GetInt(kAnimationReplay) == 2) {
		// random order: a different sprite than the current one
		int first = _state.GetInt(kAnimationFirstFrame);
		int last = _state.GetInt(kAnimationLastFrame);
		int lower = (last <= first) ? last : first;
		int count = last - lower + 1;

		if (count <= 1) {
			index = lower - 1;
		} else {
			do {
				index = lower + static_cast<int>(g_engine->getRandomNumber(count - 1)) - 1;
			} while (current == index);
		}
		_state.SetValue(kFrameCount, _state.GetInt(kFrameCount) + 1, TSendEventEnum::kNoEvent);
	} else {
		index = _state.GetBool(kPlayOppositeDirection) ? current - 1 : current + 1;
	}

	_state.SetValue(kAnimationCurrentSpriteIndex, index, TSendEventEnum::kNoEvent);

	NextSpriteSelected();
}

bool TCAnimation::EofSprite() const {
	int first = _state.GetInt(kAnimationFirstFrame);
	int last = _state.GetInt(kAnimationLastFrame);
	int lower = (last <= first) ? last : first;

	if (_data.GetInt(kAnimationReplay) == 2)
		return _state.GetInt(kFrameCount) == last - lower + 1;

	int index = _state.GetInt(kAnimationCurrentSpriteIndex);
	if (last <= index)
		return true;
	return index < lower - 1;
}

// The pause of the current sprite: its own if the animation uses individual
// pauses and the sprite has one, else the animation's.
int TCAnimation::currentPause() const {
	int index = _state.GetInt(kAnimationCurrentSpriteIndex);

	if (_data.GetBool(kAnimationUseIndividualPause) && index >= 0 && index < (int)_sprites.size()) {
		int pause = _sprites[index]->GetPause();

		if (pause != -1)
			return pause;
	}
	return _data.GetInt(kAnimationPause);
}

int TCAnimation::GetCurrentPause() const {
	return currentPause();
}

float TCAnimation::GetPauseCompletion() const {
	int pause = currentPause();
	long elapsed = _timer.GetTime();

	if (pause == 0)
		return 0.0f;
	if (elapsed > pause)
		return 1.0f;
	return (float)elapsed / (float)pause;
}

// Called every frame for a running animation.
void TCAnimation::SetCurrentSprite(bool force) {
	if (!_state.GetBool(kAnimationActive))
		return;

	// between the loops of a random-loop animation: wait
	if (_data.GetBool(kAnimationLoopRandom) && WaitBetweenLoops() && _state.GetBool(kAnimationWaiting)) {
		if (_timer.GetTime() < _state.GetInt(kAnimationWaitingTime)) {
			_currentSprite = nullptr;
			return;
		}

		_state.SetValue(kAnimationWaiting, false, TSendEventEnum::kNoEvent);
		_timer.SetTime();
	}

	int index = _state.GetInt(kAnimationCurrentSpriteIndex);
	int pause = currentPause();

	// the current sprite is still shown (a pause of -1 holds it for good)
	if (index != -1 && (_timer.GetTime() < pause || pause < 0) && !force)
		return;

	int loops = GetAnimationLoops();

	// (The original does not check for a current sprite here; TGAnimation's
	// CanRemoveCurrentSprite() does not either, so guard it.)
	if (CanRemoveCurrentSprite() && _currentSprite)
		_currentSprite->RemoveSprite();

	_timer.SetTime();
	if (index == -1)
		FirstSprite();
	else
		NextSprite();

	if (EofSprite()) {
		if (loops == 0) {
			// endless
			if (_data.GetBool(kAnimationLoopRandom)) {
				startRandomWait();
				_state.SetValue(kAnimationWaiting, true, TSendEventEnum::kNoEvent);
				_timer.SetTime();
			} else {
				FirstSprite();
			}
		} else if (loops == 1) {
			// the last loop is over
			_state.SetValue(kAnimationActive, false, TSendEventEnum::kNoEvent);
		} else {
			if (_data.GetBool(kAnimationLoopRandom)) {
				startRandomWait();
				_state.SetValue(kAnimationWaiting, true, TSendEventEnum::kNoEvent);
				_timer.SetTime();
			} else {
				FirstSprite();
			}
			_state.SetValue(kAnimationLoops, loops - 1, TSendEventEnum::kNoEvent);
		}
	}

	_currentSprite = nullptr;
	if (_state.GetBool(kAnimationActive)) {
		int current = _state.GetInt(kAnimationCurrentSpriteIndex);

		if (current >= 0 && current < (int)_sprites.size())
			_currentSprite = _sprites[current];
	}
}

int TCAnimation::GetCurrentSpriteIndex() const {
	return _state.GetInt(kAnimationCurrentSpriteIndex);
}

// (a model animation's tick instead)
int TCAnimation::GetCurrentSpriteIndexOrTick() const {
	return _state.GetInt(kAnimationCurrentSpriteIndex);
}

// The number of sprites (a model's ticks / a skeleton's duration otherwise)
int TCAnimation::GetFrameCount() const {
	return (int)_sprites.size();
}

void TCAnimation::SetPosition(const wxPoint &position, float scale) {
	_state.SetValue(kAnimationCurrentPosition, position, TSendEventEnum::kNoEvent);
	if (scale != -1.0f)
		_state.SetValue(kAnimationSize, scale, TSendEventEnum::kNoEvent);
}

// The offset of the sprite (relative to the animation's centre; a mirrored one is mirrored around it), scaled
// and moved to the animation's position.
wxPoint TCAnimation::GetCurrentSpritePosition() const {
	wxPoint result;

	x_assert(_currentSprite != nullptr, "m_pSprite != NULL", "/home/simon/Documents/jenkins/branchPillars/src/vscommon/canimation.cpp", 0x246);
	if (!_currentSprite)
		return result;

	_currentSprite->RefreshSprite(false);

	if (_currentSprite->IsMirrored()) {
		const wxPoint *center = _data.GetPoint(kAnimationCenter);
		wxPoint position = _currentSprite->GetPosition();

		result.x = center->x - (position.x + _currentSprite->GetWidth());
		result.y = position.y - center->y;
	} else {
		const wxPoint *center = _data.GetPoint(kAnimationCenter);

		result.x = -center->x;
		result.y = -center->y;
		wxPoint position = _currentSprite->GetPosition();
		result.x += position.x;
		result.y += position.y;
	}

	float scale = _state.GetFloat(kAnimationSize);
	if (scale != 100.0f) {
		scale /= 100.0f;
		result.x = (int)(result.x * scale + (result.x < 0 ? -0.5 : 0.5));
		result.y = (int)(result.y * scale + (result.y < 0 ? -0.5 : 0.5));
	}

	const wxPoint *current = _state.GetPoint(kAnimationCurrentPosition);
	result.x += current->x;
	result.y += current->y;
	return result;
}

long TCAnimation::GetCalledTime() const {
	return _timer.GetTime();
}

bool TCAnimation::IsSpriteIndexValid() const {
	int index = _state.GetInt(kAnimationCurrentSpriteIndex);

	return index >= 0 && index < (int)_sprites.size();
}

bool TCAnimation::IsRandomOrder() const {
	return _data.GetInt(kAnimationReplay) == 2;
}

bool TCAnimation::IsLoopRandom() const {
	return _data.GetBool(kAnimationLoopRandom);
}

bool TCAnimation::IsFinished() const {
	return !_state.GetBool(kAnimationActive);
}

bool TCAnimation::IsWaiting() const {
	return _state.GetBool(kAnimationWaiting);
}

bool TCAnimation::IsEndless() const {
	return _state.GetInt(kAnimationLoops) == 0;
}

bool TCAnimation::IsMoveAnimation() const {
	return _data.GetBool(kAnimationMove);
}

} // End of namespace Visionnaire
