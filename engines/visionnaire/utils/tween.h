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

#ifndef VISIONNAIRE_UTILS_TWEEN_H
#define VISIONNAIRE_UTILS_TWEEN_H

// The tweens (the changes of a number over a time) of the scripts and of the action parts that move objects.

#include <functional>
#include <string>

#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class Tween {
public:
	Tween() : Tween(0.0, 0.0, 0.0, nullptr, false, false) {
	}
	/** `duration`: milliseconds (a duration that is not above 0 is taken as 1). */
	Tween(double begin, double end, double duration, std::function<double(double)> easing, bool loop, bool pingPong);

	/** The tween goes on by `deltaMs` milliseconds. */
	void Update(float deltaMs);
	bool IsFinished() const;
	/** The value now (begin + (end - begin) * easing(the part of the time that is gone)). */
	double GetValue() const {
		return _value;
	}

	// The name a script gave a tween (TGameControl::StartTween(const Tween &, const std::string &)).
	std::string name;

private:
	double _elapsed;
	double _duration;
	double _begin;
	double _end;
	double _value;
	bool _loop;
	bool _pingPong;
	std::function<double(double)> _easing;
};

struct TVisObjTween {
	TVisObjTween() : field(0) {
	}
	/** `x` changes the number (or the x of a point) of `field` of `target`, `y` the y of a point. */
	TVisObjTween(const Tween &x, const TVisObjRef &target, int field, const Tween &y)
		: x(x), y(y), target(target), field(field) {
	}

	Tween x;
	Tween y;
	TVisObjRef target;
	int field;

	/** Goes on by `deltaMs` milliseconds and sets the field; whether it goes on (false: both
	 *  tweens are over, or the field is of a type that cannot be tweened). */
	bool update(double deltaMs);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_TWEEN_H
