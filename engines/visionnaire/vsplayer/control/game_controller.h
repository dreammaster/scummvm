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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H
#define VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H

#include "common/std/utility.h"
#include "common/std/vector.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

// Note the overlap: HapticNewEffectLeftRight requires effectType == 2 exactly (TCET_LeftRight), while
// HapticNewEffectPeriodic's own check accepts the contiguous range [1,5] (a single "(type-1) <= 4" comparison,
// cheaper than an exact match per waveform) - which technically also lets 2 through.
enum TControllerEffectType {
	TCET_Constant = 0,
	TCET_Sine = 1,
	TCET_LeftRight = 2,
	TCET_Triangle = 3,
	TCET_SawtoothUp = 4,
	TCET_SawtoothDown = 5,
	TCET_Ramp = 6,
	TCET_Spring = 7,
	TCET_Damper = 8,
	TCET_Inertia = 9,
	TCET_Friction = 10,
};

enum TControllerEffectDirection {
	TCED_Polar = 1,
	TCED_Cartesian = 2,
	TCED_Spherical = 3,
};

int ConvertHapticEffectType(TControllerEffectType type);
int ConvertHapticEffectDirection(TControllerEffectDirection direction);

class TGameController {
public:
	TGameController();
	virtual ~TGameController();

	// Called with the raw controller-axis position and the game's mouse
	// deadzone/scale settings; writes the resulting cursor delta into the
	// movex/movey globals.
	static void ControllerAxisMouseMove(wxPoint pos, int threshold, int scaleAdjust);

	// Same idea for character (analog-walk) movement, but stateful: it also detects the stick returning to
	// center and flags stopped_char so walk-cycle animation can stop.
	static void ControllerAxisCharacterMove(wxPoint pos, int threshold);

	bool HapticStartRumble(float strength, unsigned int lengthMs);
	bool HapticStopRumble();
	bool HapticStartEffect(int effectHandle);
	bool HapticStopEffect(int effectHandle);
	bool HapticControllerStartEffect(int localEffectIndex);
	bool HapticControllerStopEffect(int localEffectIndex);
	bool HapticStopAll();

	/** The controllers that are open, with their haptic device (`system.controllerCount` ...). */
	static const Std::vector<Std::pair<SDL_GameController *, SDL_Haptic *>> &GetGameControllers() {
		return _gamecontrollers;
	}

	// Returns the joystick instance ID on success (existing entry's ID if
	// this joystick was already added), or -1 on failure.
	int AddGameController(int joystickIndex);
	// Returns the removed controller's instance ID.
	int RemoveGameController(int instanceId);

	// Uploads `effect` to every haptic-capable controller that reports support for `effectType`'s SDL
	// effect-type bit, assigns it a new shared handle, and returns that handle (or -1 if no controller accepted
	// it).
	int HapticControllerEffectUpload(TControllerEffectType effectType, SDL_HapticEffect effect);

	// Each of these builds an SDL_HapticEffect from its parameters (a parameter value of -1 means "leave this
	// field at its zero default") and uploads it via HapticControllerEffectUpload.
	int HapticNewEffectLeftRight(TControllerEffectType effectType, int length, int largeMagnitude,
	                             int smallMagnitude);
	int HapticNewEffectRamp(TControllerEffectType effectType, TControllerEffectDirection direction,
	                        int *dirComponents, int length, int delay, int start, int end, int attackLength,
	                        int attackLevel, int fadeLength, int fadeLevel);
	int HapticNewEffectPeriodic(TControllerEffectType effectType, TControllerEffectDirection direction,
	                            int *dirComponents, int length, int delay, int period, int magnitude, int offset,
	                            int phase, int attackLength, int attackLevel, int fadeLength, int fadeLevel);
	int HapticNewEffectCondition(TControllerEffectType effectType, int length, int delay, int rightSat, int leftSat,
	                             int rightCoeff, int leftCoeff, int deadband, int center);
	int HapticNewEffectConstant(TControllerEffectType effectType, TControllerEffectDirection direction,
	                            int *dirComponents, int length, int delay, int level, int attackLength,
	                            int attackLevel, int fadeLength, int fadeLevel);

private:
	static Std::vector<Std::pair<SDL_GameController *, SDL_Haptic *>> _gamecontrollers;
	// {handle, per-controller SDL effect index} - handle is a sequentially assigned id (current size + 1 at
	// upload time) shared by every controller a given HapticNewEffect* call succeeded on; see
	// HapticControllerEffectUpload.
	static Std::vector<Std::pair<int, int>> _gamecontrollerHapticEffects;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H
