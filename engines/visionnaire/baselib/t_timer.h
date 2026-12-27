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

#ifndef VISIONNAIRE_BASELIB_T_TIMER_H
#define VISIONNAIRE_BASELIB_T_TIMER_H

namespace Visionnaire {

class TTimer {
public:
	TTimer();
	~TTimer() = default;

	// Elapsed milliseconds since the last SetTime() (or construction), via wxLongLong::ToLong() - hence `long`,
	// not a wider integer type.
	long GetTime() const;
	void SetTime();
	// Shifts the reference point by `delta` milliseconds - a positive delta makes GetTime() report LESS elapsed
	// time (as if SetTime() had been called later than it really was).
	void AdjustTimer(long delta);
	// Ignores `this` entirely - just a tail call to wxMilliSleep(ms), despite the "Until" name suggesting it
	// might reference the timer's own state.
	void WaitUntil(long ms);

private:
	long long _setAt = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_TIMER_H
