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

#ifndef VISIONNAIRE_UTILS_EASING_H
#define VISIONNAIRE_UTILS_EASING_H

// Robert Penner's easing functions, used by the tweens: each takes the elapsed part of the time (0 to 1)
// and gives the elapsed part of the way.

namespace Visionnaire {

typedef double (*EasingFunction)(double);

struct Easing {
	static double BackIn(double t);
	static double BackOut(double t);
	static double BackInOut(double t);
	static double BounceIn(double t);
	static double BounceOut(double t);
	static double BounceInOut(double t);
	static double CircIn(double t);
	static double CircOut(double t);
	static double CircInOut(double t);
	static double CubicIn(double t);
	static double CubicOut(double t);
	static double CubicInOut(double t);
	static double ElasticIn(double t);
	static double ElasticOut(double t);
	static double ElasticInOut(double t);
	/** The way goes on as the time does. */
	static double LinearIn(double t) {
		return t;
	}
	static double LinearOut(double t);
	static double LinearInOut(double t);
	/** Nothing happens until the time is over (the way is 0, and 1 at the end). */
	static double NoneIn(double t);
	static double NoneOut(double t);
	static double NoneInOut(double t);
	static double QuadIn(double t);
	static double QuadOut(double t);
	static double QuadInOut(double t);
	static double QuartIn(double t);
	static double QuartOut(double t);
	static double QuartInOut(double t);
	static double QuintIn(double t);
	static double QuintOut(double t);
	static double QuintInOut(double t);
	static double SineIn(double t);
	static double SineOut(double t);
	static double SineInOut(double t);

	static double easing_back_func(double t);
	static double easing_bounce_func(double t);
	static double easing_circ_func(double t);
	static double easing_cubic_func(double t);
	static double easing_elastic_func(double t);
	static double easing_expo_func(double t);
	static double easing_linear_func(double t);
	static double easing_quad_func(double t);
	static double easing_quart_func(double t);
	static double easing_quint_func(double t);
	static double easing_sine_func(double t);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_EASING_H
