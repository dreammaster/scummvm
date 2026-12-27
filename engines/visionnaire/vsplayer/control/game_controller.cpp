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

#include "visionnaire/vsplayer/control/game_controller.h"

#include <cmath>
#include <cstring>

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

std::vector<std::pair<SDL_GameController *, SDL_Haptic *>> TGameController::_gamecontrollers;
std::vector<std::pair<int, int>> TGameController::_gamecontrollerHapticEffects;

int ConvertHapticEffectType(TControllerEffectType type) {
	if (static_cast<unsigned>(type) > 10)
		return -1;
	switch (type) {
	case TCET_Constant:
		return 1 << 0;      // SDL_HAPTIC_CONSTANT
	case TCET_Sine:
		return 1 << 3;          // SDL_HAPTIC_SINE
	case TCET_LeftRight:
		return 1 << 10;    // SDL_HAPTIC_LEFTRIGHT
	case TCET_Triangle:
		return 1 << 4;      // SDL_HAPTIC_TRIANGLE
	case TCET_SawtoothUp:
		return 1 << 5;    // SDL_HAPTIC_SAWTOOTHUP
	case TCET_SawtoothDown:
		return 1 << 6;  // SDL_HAPTIC_SAWTOOTHDOWN
	case TCET_Ramp:
		return 1 << 2;          // SDL_HAPTIC_RAMP
	case TCET_Spring:
		return 1 << 16;       // SDL_HAPTIC_SPRING
	case TCET_Damper:
		return 1 << 17;       // SDL_HAPTIC_DAMPER
	case TCET_Inertia:
		return 1 << 18;      // SDL_HAPTIC_INERTIA
	case TCET_Friction:
		return 1 << 19;     // SDL_HAPTIC_FRICTION
	}
	return -1;
}

int ConvertHapticEffectDirection(TControllerEffectDirection direction) {
	switch (direction) {
	case TCED_Polar:
		return 0;       // SDL_HAPTIC_POLAR
	case TCED_Cartesian:
		return 1;   // SDL_HAPTIC_CARTESIAN
	case TCED_Spherical:
		return 2;   // SDL_HAPTIC_SPHERICAL
	}
	return -1;
}

TGameController::TGameController() = default;
TGameController::~TGameController() = default;

void TGameController::ControllerAxisMouseMove(wxPoint pos, int threshold, int scaleAdjust) {
	int divisor = threshold - scaleAdjust;
	movex = (std::abs(pos.x) > threshold) ? (pos.x / divisor) : 0;
	movey = (std::abs(pos.y) > threshold) ? (pos.y / divisor) : 0;
}

void TGameController::ControllerAxisCharacterMove(wxPoint pos, int threshold) {
	// Contribution carried into the shared Y-axis check below: abs(pos.x) and pos.x itself when X is beyond the
	// threshold, or 0/0 when it's centered.
	int xMagnitude;
	int xRaw;

	if (std::abs(pos.x) > threshold) {
		charmovex = pos.x;
		xMagnitude = std::abs(pos.x);
		xRaw = pos.x;
	} else {
		int oldX = charmovex;
		int oldY = charmovey;
		charmovex = 0;
		if (oldY == 0 && oldX != 0) {
			stopped_char = 1;
		}
		xMagnitude = 0;
		xRaw = 0;
	}

	if (std::abs(pos.y) > threshold) {
		charmovey = pos.y;
		return;
	}

	int oldCharmovey = charmovey;
	charmovey = 0;
	if (xMagnitude + std::abs(oldCharmovey) == 0)
		return;
	if (xRaw != 0)
		return;
	stopped_char = 1;
}

bool TGameController::HapticStartRumble(float strength, unsigned int lengthMs) {
	bool result = false;
	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		SDL_HapticRumblePlay(haptic, strength, lengthMs);
		result = true;
	}
	return result;
}

bool TGameController::HapticStopRumble() {
	bool result = false;
	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		SDL_HapticRumbleStop(haptic);
		result = true;
	}
	return result;
}

bool TGameController::HapticStartEffect(int effectHandle) {
	bool result = false;
	for (auto& [handle, localIndex] : _gamecontrollerHapticEffects) {
		if (handle != effectHandle)
			continue;
		bool ranHere = false;
		for (auto& [controller, haptic] : _gamecontrollers) {
			(void)controller;
			if (!haptic)
				continue;
			if (SDL_HapticRunEffect(haptic, localIndex, 1) == 0)
				ranHere = true;
		}
		if (ranHere)
			result = true;
	}
	return result;
}

bool TGameController::HapticStopEffect(int effectHandle) {
	bool result = false;
	for (auto& [handle, localIndex] : _gamecontrollerHapticEffects) {
		if (handle != effectHandle)
			continue;
		bool stoppedHere = false;
		for (auto& [controller, haptic] : _gamecontrollers) {
			(void)controller;
			if (!haptic)
				continue;
			if (SDL_HapticStopEffect(haptic, localIndex) == 0)
				stoppedHere = true;
		}
		if (stoppedHere)
			result = true;
	}
	return result;
}

bool TGameController::HapticControllerStartEffect(int localEffectIndex) {
	bool result = false;
	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		if (SDL_HapticRunEffect(haptic, localEffectIndex, 1) == 0)
			result = true;
	}
	return result;
}

bool TGameController::HapticControllerStopEffect(int localEffectIndex) {
	bool result = false;
	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		if (SDL_HapticStopEffect(haptic, localEffectIndex) == 0)
			result = true;
	}
	return result;
}

bool TGameController::HapticStopAll() {
	bool result = false;
	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		SDL_HapticStopAll(haptic);
		result = true;
	}
	return result;
}

int TGameController::AddGameController(int joystickIndex) {
	if (!SDL_IsGameController(joystickIndex))
		return -1;

	SDL_GameController *controller = SDL_GameControllerOpen(joystickIndex);
	int newInstanceId = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));

	for (auto& [existingController, existingHaptic] : _gamecontrollers) {
		(void)existingHaptic;
		if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(existingController)) == newInstanceId) {
			// Already tracked (e.g. a duplicate add event) - close the
			// newly-opened handle and report the existing entry's id.
			SDL_GameControllerClose(controller);
			return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(existingController));
		}
	}

	if (!controller)
		return -1;

	if (wxLog::loglevel > 1) {
		wxString name;
		toUTF(&name, SDL_GameControllerName(controller));
		wxLog::logexpanded(L"Added controller: %s", name.c_str());
	}

	SDL_Joystick *joystick = SDL_GameControllerGetJoystick(controller);
	SDL_Haptic *haptic = nullptr;

	if (SDL_JoystickIsHaptic(joystick)) {
		haptic = SDL_HapticOpenFromJoystick(joystick);
		if (wxLog::loglevel > 1) {
			wxLog::logexpanded(L"Haptic effects available: %d", SDL_HapticNumEffects(haptic));
			wxLog::logexpanded(L"Haptic features: %d", SDL_HapticQuery(haptic));
		}
		if (SDL_HapticRumbleSupported(haptic)) {
			if (SDL_HapticRumbleInit(haptic) != 0) {
				if (wxLog::loglevel > 1) {
					wxString error;
					toUTF(&error, SDL_GetError());
					wxLog::logexpanded(L"Haptic rumble init failed: %s", error.c_str());
				}
				SDL_HapticClose(haptic);
				haptic = nullptr;
			}
		} else {
			SDL_HapticClose(haptic);
			if (wxLog::loglevel > 1)
				wxLog::logexpanded(L"Haptic rumble not supported");
			haptic = nullptr;
		}
	}

	_gamecontrollers.push_back({controller, haptic});
	return SDL_JoystickInstanceID(joystick);
}

int TGameController::RemoveGameController(int instanceId) {
	auto it = _gamecontrollers.begin();
	for (; it != _gamecontrollers.end(); ++it) {
		if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(it->first)) == instanceId)
			break;
	}
	x_assert(it != _gamecontrollers.end(), "gamecontroller_it != _gamecontrollers.end()",
	         "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/control/gameController.cpp", 0xC6);

	if (it->second) {
		SDL_HapticClose(it->second);
		it->second = nullptr;
	}
	if (it->first) {
		if (wxLog::loglevel > 1) {
			wxString name;
			toUTF(&name, SDL_GameControllerName(it->first));
			wxLog::logexpanded(L" ");
		}
		SDL_GameControllerClose(it->first);
		it->first = nullptr;
	}
	_gamecontrollers.erase(it);
	return instanceId;
}

int TGameController::HapticControllerEffectUpload(TControllerEffectType effectType, SDL_HapticEffect effect) {
	int effectTypeBit = ConvertHapticEffectType(effectType);
	int newHandle = static_cast<int>(_gamecontrollerHapticEffects.size()) + 1;
	int result = -1;

	for (auto& [controller, haptic] : _gamecontrollers) {
		if (!haptic)
			continue;
		if (SDL_HapticQuery(haptic) & effectTypeBit) {
			int localEffectIndex = SDL_HapticNewEffect(haptic, &effect);
			if (localEffectIndex != -1) {
				_gamecontrollerHapticEffects.push_back({newHandle, localEffectIndex});
				result = newHandle;
			}
		} else if (wxLog::loglevel > 0) {
			wxString name;
			toUTF(&name, SDL_GameControllerName(controller));
			wxLog::logexpanded(L"Controller %s does not support this haptic effect type", name.c_str());
		}
	}
	return result;
}

int TGameController::HapticNewEffectLeftRight(TControllerEffectType effectType, int length, int largeMagnitude,
        int smallMagnitude) {
	if (effectType != TCET_LeftRight) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Unsupported haptic effect type");
		return -1;
	}

	SDL_HapticEffect effect{};
	int typeBit = ConvertHapticEffectType(effectType);
	effect.leftright.type = static_cast<Uint16>(typeBit);
	if (length != -1)
		effect.leftright.length = static_cast<Uint32>(length);
	if (largeMagnitude != -1)
		effect.leftright.large_magnitude = static_cast<Uint16>(largeMagnitude);
	if (smallMagnitude != -1)
		effect.leftright.small_magnitude = static_cast<Uint16>(smallMagnitude);

	return HapticControllerEffectUpload(effectType, effect);
}

static void ApplyDirection(SDL_HapticDirection &outDirection, TControllerEffectDirection direction,
                           const int *components) {
	outDirection.type = static_cast<Uint8>(ConvertHapticEffectDirection(direction));
	switch (direction) {
	case TCED_Polar:
		if (components[0])
			outDirection.dir[0] = components[0];
		break;
	case TCED_Cartesian:
		if (components[0])
			outDirection.dir[0] = components[0];
		if (components[1])
			outDirection.dir[1] = components[1];
		if (components[2])
			outDirection.dir[2] = components[2];
		break;
	case TCED_Spherical:
		if (components[0])
			outDirection.dir[0] = components[0];
		if (components[1])
			outDirection.dir[1] = components[1];
		break;
	}
}

// The parameters are those of the ramp effect of SDL, without the button and the interval.
int TGameController::HapticNewEffectRamp(TControllerEffectType effectType, TControllerEffectDirection direction,
        int *dirComponents, int length, int delay, int start, int end, int attackLength, int attackLevel,
        int fadeLength, int fadeLevel) {
	int typeBit = ConvertHapticEffectType(effectType);
	(void)typeBit;

	if (effectType != TCET_Ramp) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Unsupported haptic effect type");
		return -1;
	}

	SDL_HapticEffect effect{};
	effect.ramp.type = static_cast<Uint16>(ConvertHapticEffectType(effectType));
	ApplyDirection(effect.ramp.direction, direction, dirComponents);
	if (length != -1)
		effect.ramp.length = static_cast<Uint32>(length);
	if (delay != -1)
		effect.ramp.delay = static_cast<Uint16>(delay);
	if (start != -1)
		effect.ramp.start = static_cast<Sint16>(start);
	if (end != -1)
		effect.ramp.end = static_cast<Sint16>(end);
	if (attackLength != -1)
		effect.ramp.attack_length = static_cast<Uint16>(attackLength);
	if (attackLevel != -1)
		effect.ramp.attack_level = static_cast<Uint16>(attackLevel);
	if (fadeLength != -1)
		effect.ramp.fade_length = static_cast<Uint16>(fadeLength);
	if (fadeLevel != -1)
		effect.ramp.fade_level = static_cast<Uint16>(fadeLevel);

	return HapticControllerEffectUpload(effectType, effect);
}

// The parameters are those of the periodic effect of SDL, without the button and the interval.
int TGameController::HapticNewEffectPeriodic(TControllerEffectType effectType, TControllerEffectDirection direction,
        int *dirComponents, int length, int delay, int period, int magnitude, int offset, int phase,
        int attackLength, int attackLevel, int fadeLength, int fadeLevel) {
	if (effectType < TCET_Sine || effectType > TCET_SawtoothDown) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Unsupported haptic effect type");
		return -1;
	}

	SDL_HapticEffect effect{};
	effect.periodic.type = static_cast<Uint16>(ConvertHapticEffectType(effectType));
	ApplyDirection(effect.periodic.direction, direction, dirComponents);
	if (length != -1)
		effect.periodic.length = static_cast<Uint32>(length);
	if (delay != -1)
		effect.periodic.delay = static_cast<Uint16>(delay);
	if (period != -1)
		effect.periodic.period = static_cast<Uint16>(period);
	if (magnitude != -1)
		effect.periodic.magnitude = static_cast<Sint16>(magnitude);
	if (offset != -1)
		effect.periodic.offset = static_cast<Sint16>(offset);
	if (phase != -1)
		effect.periodic.phase = static_cast<Uint16>(phase);
	if (attackLength != -1)
		effect.periodic.attack_length = static_cast<Uint16>(attackLength);
	if (attackLevel != -1)
		effect.periodic.attack_level = static_cast<Uint16>(attackLevel);
	if (fadeLength != -1)
		effect.periodic.fade_length = static_cast<Uint16>(fadeLength);
	if (fadeLevel != -1)
		effect.periodic.fade_level = static_cast<Uint16>(fadeLevel);

	return HapticControllerEffectUpload(effectType, effect);
}

int TGameController::HapticNewEffectCondition(TControllerEffectType effectType, int length, int delay, int rightSat,
        int leftSat, int rightCoeff, int leftCoeff, int deadband, int center) {
	if (effectType < TCET_Spring || effectType > TCET_Friction) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Unsupported haptic effect type");
		return -1;
	}

	SDL_HapticEffect effect{};
	effect.condition.type = static_cast<Uint16>(ConvertHapticEffectType(effectType));
	if (length != -1)
		effect.condition.length = static_cast<Uint32>(length);
	if (delay != -1)
		effect.condition.delay = static_cast<Uint16>(delay);

	for (auto& [controller, haptic] : _gamecontrollers) {
		(void)controller;
		if (!haptic)
			continue;
		for (int axis = 0; axis < SDL_HapticNumAxes(haptic); ++axis) {
			if (rightSat != -1)
				effect.condition.right_sat[axis] = static_cast<Uint16>(rightSat);
			if (leftSat != -1)
				effect.condition.left_sat[axis] = static_cast<Uint16>(leftSat);
			if (rightCoeff != -1)
				effect.condition.right_coeff[axis] = static_cast<Sint16>(rightCoeff);
			if (leftCoeff != -1)
				effect.condition.left_coeff[axis] = static_cast<Sint16>(leftCoeff);
			if (deadband != -1)
				effect.condition.deadband[axis] = static_cast<Uint16>(deadband);
			if (center != -1)
				effect.condition.center[axis] = static_cast<Sint16>(center);
		}
	}

	return HapticControllerEffectUpload(effectType, effect);
}

int TGameController::HapticNewEffectConstant(TControllerEffectType effectType, TControllerEffectDirection direction,
        int *dirComponents, int length, int delay, int level, int attackLength,
        int attackLevel, int fadeLength, int fadeLevel) {
	if (effectType != TCET_Constant) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Unsupported haptic effect type");
		return -1;
	}

	SDL_HapticEffect effect{};
	effect.constant.type = static_cast<Uint16>(ConvertHapticEffectType(effectType));
	ApplyDirection(effect.constant.direction, direction, dirComponents);
	if (length != -1)
		effect.constant.length = static_cast<Uint32>(length);
	if (delay != -1)
		effect.constant.delay = static_cast<Uint16>(delay);
	if (level != -1)
		effect.constant.level = static_cast<Sint16>(level);
	if (attackLength != -1)
		effect.constant.attack_length = static_cast<Uint16>(attackLength);
	if (attackLevel != -1)
		effect.constant.attack_level = static_cast<Uint16>(attackLevel);
	if (fadeLength != -1)
		effect.constant.fade_length = static_cast<Uint16>(fadeLength);
	if (fadeLevel != -1)
		effect.constant.fade_level = static_cast<Uint16>(fadeLevel);

	return HapticControllerEffectUpload(effectType, effect);
}

} // End of namespace Visionnaire
