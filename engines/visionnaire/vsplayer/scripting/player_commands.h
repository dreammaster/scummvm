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

#ifndef VISIONNAIRE_VSPLAYER_SCRIPTING_PLAYER_COMMANDS_H
#define VISIONNAIRE_VSPLAYER_SCRIPTING_PLAYER_COMMANDS_H

// The commands of the scripts that only the player has.

#include "visionnaire/utils/easing.h"

namespace Visionnaire {

/** The easing of the scripts' number (0 to 32, the globals `easeBackIn` ... of SetEnums); an unknown number is linear. */
EasingFunction easingByNumber(int number);

void Register_CmdCreateEvent();
void Register_CmdCreateHapticEffectCondition();
void Register_CmdCreateHapticEffectConstant();
void Register_CmdCreateHapticEffectLeftRight();
void Register_CmdCreateHapticEffectPeriodic();
void Register_CmdCreateHapticEffectRamp();
void Register_CmdCreateScreenshot();
void Register_CmdGetCursorPos();
void Register_CmdGetGameClientAchievement();
void Register_CmdGetGameClientStat();
void Register_CmdGetProperty();
void Register_CmdGetSoundId();
void Register_CmdGetSoundProperty();
void Register_CmdGetVolume();
void Register_CmdGetWindowBrightness();
void Register_CmdGetWindowMode();
void Register_CmdInitGameClient();
void Register_CmdIsPointInsidePolygon();
void Register_CmdRegisterEventHandler();
void Register_CmdRegisterHookFunction();
void Register_CmdReplaceGame();
void Register_CmdResetGameClientStats();
void Register_CmdSetCursorPos();
void Register_CmdSetGameClientAchievement();
void Register_CmdSetGameClientStat();
void Register_CmdSetSoundProperty();
void Register_CmdSetVolume();
void Register_CmdSetWindowBrightness();
void Register_CmdSetWindowSize();
void Register_CmdSetWindowTitle();
void Register_CmdShaderCompile();
void Register_CmdShaderSetOptions();
void Register_CmdShaderUniform();
void Register_CmdStartAction();
void Register_CmdStartAnimation();
void Register_CmdStartDefaultBrowser();
void Register_CmdStartHapticEffect();
void Register_CmdStartHapticRumble();
void Register_CmdStartObjectTween();
void Register_CmdStartSound();
void Register_CmdStartTween();
void Register_CmdStopAction();
void Register_CmdStopAnimation();
void Register_CmdStopHapticEffect();
void Register_CmdStopHapticRumble();
void Register_CmdStopSound();
void Register_CmdToggleSoundPause();
void Register_CmdToggleWindowMode();
void Register_CmdUnregisterEventHandler();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_SCRIPTING_PLAYER_COMMANDS_H
