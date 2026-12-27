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

#include "visionnaire/utils/tween.h"

#include <algorithm>

#include "visionnaire/datastruct/type.h"
#include "visionnaire/datastruct/visionaire_object.h"

namespace Visionnaire {

Tween::Tween(double begin, double end, double duration, std::function<double(double)> easing, bool loop, bool pingPong)
	: _elapsed(0.0), _duration(duration > 0.0 ? duration : 1.0), _begin(begin), _end(end), _value(0.0), _loop(loop),
	  _pingPong(pingPong), _easing(easing) {
}

// The time goes on (not past the duration); when the tween has reached its end and loops, it starts again
// (turned round, when it pings and pongs).
void Tween::Update(float deltaMs) {
	_elapsed += std::min((double)deltaMs, _duration - _elapsed);

	// (an empty easing is a bad cast, as std::function throws it)
	double progress = _easing(_elapsed / _duration);

	_value = _begin + (_end - _begin) * progress;

	if (_elapsed >= _duration && _loop) {
		if (_pingPong)
			std::swap(_begin, _end);

		_elapsed = 0.0;
	}
}

bool Tween::IsFinished() const {
	return _elapsed >= _duration;
}

// The x tween makes the number (the field's type 1) or the float (4) or the x of the point (13); the y of the
// point is the other tween's.
bool TVisObjTween::update(double deltaMs) {
	x.Update((float)deltaMs);
	y.Update((float)deltaMs);

	switch ((eTypeData)target.GetObjectPointer()->GetTypeField(field)) {
	case eTypeData::kInt:
		target.SetValue(field, (int)x.GetValue(), TSendEventEnum::kForce);
		return !x.IsFinished() || !y.IsFinished();
	case eTypeData::kPoint: {
		wxPoint point;

		point.x = (int)x.GetValue();
		point.y = (int)y.GetValue();
		target.SetValue(field, point, TSendEventEnum::kForce);
		return !x.IsFinished() || !y.IsFinished();
	}
	case eTypeData::kFloat:
		target.SetValue(field, (float)x.GetValue(), TSendEventEnum::kForce);
		return !x.IsFinished() || !y.IsFinished();
	default:
		return false;
	}
}

} // End of namespace Visionnaire
