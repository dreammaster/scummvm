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

// The constants the scripts get as globals: the id of every field (SetField), the number of every
// table (SetTables), and the enums (SetEnums). They are in the Lua state when the scripts run, so a
// script can say `GetInt(obj, VName)` or `eFadeIn` and not the numbers.
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"

#include <cwchar>

#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

// The global is named "V" and then the XML name of the field, and holds the id of the field.
void SetField(int field) {
	lua_pushnumber(L, field);

	wxString name = wxString(L"V") + TXMLNames::GetString(field);

	lua_setglobal(L, name.mb_str());

	if (g_engineVersion == EngineVersion::k2009 && field >= 52) {
		// The scripts of the 2009 build name a field by its XML name, which there is "T" and the number of the field in that build
		// (48 less than in this one: see t_xml_names.cpp), as in the script "GetVolume": MusicValue:setValue(T280, MusicVolume).
		wchar_t text[32];

		std::swprintf(text, 32, L"T%d", field - 48);
		lua_pushnumber(L, field);
		lua_setglobal(L, wxString(text).mb_str());
	}
}

// The ids of the fields; the last is 0x347.
void SetFields() {
	for (int field = 0x65; field != 0x348; field++)
		SetField(field);
}

// Every table of the game's data (-1 to 0x26) is a global with the name of the table, holding its number.
void SetTables() {
	for (int table = -1; table != 0x27; table++) {
		lua_pushnumber(L, table);

		lua_setglobal(L, luaGame->GetVisTableName(table, true).mb_str());
	}
}

namespace {

struct EnumConstant {
	const char *name;
	int value;
};

// In the order the original sets them.
const EnumConstant kEnumConstants[] = {
	{"eTransparencyUndefined", -1},
	{"eTransparencyAlpha", 2},
	{"eTransparencyNone", 0},
	{"eTransparencyColorKey", 1},
	{"eExecutionTypeRightMouseClick", 0},
	{"eExecutionTypeMouseEntersArea", 1},
	{"eExecutionTypeMouseLeavesArea", 2},
	{"eExecutionTypeFixtureDropped", 3},
	{"eExecutionTypeCalledByOtherAction", 5},
	{"eExecutionTypeActionCommand", 6},
	{"eExecutionTypeLeftMouseClickIm", 7},
	{"eExecutionTypeLeftMouseDblClick", 12},
	{"eExecutionTypeLeftMouseDblClickIm", 13},
	{"eExecutionTypeLeftMouseHold", 14},
	{"eExecutionTypeLeftMouseHoldIm", 15},
	{"eExecutionTypeRightMouseClickIm", 16},
	{"eExecutionTypeActionCommandIm", 17},
	{"eExecutionTypeCommandMouseClickIm", 18},
	{"eExecutionTypeCombinedCommandMouseClickIm", 19},
	{"eExecutionTypeFixtureDroppedIm", 20},
	{"eExecutionTypeActionCommandBoth", 21},
	{"eExecutionTypeActionCommandImBoth", 22},
	{"eExecutionTypeActionCommandOther", 23},
	{"eExecutionTypeActionCommandImOther", 24},
	{"eExecutionTypeFixtureDroppedBoth", 25},
	{"eExecutionTypeFixtureDroppedImBoth", 26},
	{"eExecutionTypeFixtureDroppedOther", 27},
	{"eExecutionTypeFixtureDroppedImOther", 28},
	{"eAtBeginningOfScene", 31},
	{"eAtEndOfScene", 32},
	{"eReplayNormal", 0},
	{"eReplayReverse", 1},
	{"eReplayRandom", 2},
	{"eButtonNormal", 0},
	{"eButtonCombined", 1},
	{"eButtonGive", 2},
	{"eButtonPlaceholder", 0},
	{"eButtonScrollUp", 1},
	{"eButtonScrollDown", 2},
	{"eButtonCommand", 3},
	{"eButtonActionArea", 4},
	{"eButtonCommandGroup", 5},
	{"eButtonCommandInGroup", 6},
	{"eButtonNormal", 0},
	{"eButtonCombined", 1},
	{"eButtonGive", 2},
	{"eUseOnAll", 0},
	{"eUseOnCharacters", 1},
	{"eUseOnObjects", 2},
	{"eNoAnim", 0},
	{"eWalkAnim", 1},
	{"eTalkAnim", 2},
	{"eStandingAnim", 3},
	{"eCharacterAnim", 4},
	{"eRandomAnim", 5},
	{"eDialogReturnToSame", 0},
	{"eDialogReturnToUpper", 1},
	{"eDialogReturnToEnd", 2},
	{"eLinearInterpolation", 0},
	{"eNearestNeighborInterpolation", 1},
	{"eTriLinearInterpolation", 2},
	{"eMainContainer", 0},
	{"eSingleContainer", 1},
	{"eMultipleContainers", 2},
	{"eSetStdCommandAlways", 0},
	{"eSetStdCommandNever", 1},
	{"eSetStdCommandOnSuccess", 2},
	{"eMouseActionBehaviourDoNotSendCharacter", 0},
	{"eMouseActionBehaviourSendCharacterToCursor", 1},
	{"eMouseActionBehaviourSendCharacterToObjects", 2},
	{"eTextAndSpeechOutput", 0},
	{"eOnlySpeechOutput", 1},
	{"eOnlyTextOutput", 2},
	{"eDrawNoActionText", 0},
	{"eDrawActionTextAtCurrentPos", 1},
	{"eDrawActionTextAtRect", 2},
	{"eDisableInteractionNever", 0},
	{"eDisableInteractionCharacterAnim", 1},
	{"eDisableInteractionAlways", 2},
	{"eShaderExcludeNothing", 0},
	{"eShaderExcludeInterfaces", 1},
	{"eShaderExcludeTextsAndCursor", 2},
	{"eShaderExcludeCursor", 3},
	{"eFadeNo", 0},
	{"eFadeIn", 1},
	{"eFadeOut", 2},
	{"eFadeInAndOut", 3},
	{"eFadeToNew", 4},
	{"eShiftLeft", 5},
	{"eShiftRight", 6},
	{"eTunnelEffect", 7},
	{"eTunnelEffectFadeOut", 8},
	{"eTunnelEffectFadeIn", 9},
	{"eFadeKeep", 10},
	{"eFadeShader", 11},
	{"eInterfaceDisplacementTop", 0},
	{"eInterfaceDisplacementBottom", 1},
	{"eInterfaceDisplacementLeft", 2},
	{"eInterfaceDisplacementRight", 3},
	{"eInterfaceDisplacementAbsolute", 4},
	{"eInterfaceDisplacementRelative", 5},
	{"eScriptTypeExecution", 0},
	{"eScriptTypeDefinition", 1},
	{"eAlignLeft", 0},
	{"eAlignRight", 1},
	{"eAlignCentered", 2},
	{"eAlignLeftWithCenterPos", 3},
	{"eAlignRightWithCenterPos", 4},
	{"eAlignCenteredWithLeftPos", 5},
	{"eMusicVolume", 0},
	{"eSoundVolume", 1},
	{"eSpeechVolume", 2},
	{"eMovieVolume", 3},
	{"eGlobalVolume", 4},
	{"eEvtMouseMove", 1},
	{"eEvtMouseLeftButtonDoubleClick", 2},
	{"eEvtMouseLeftButtonDown", 3},
	{"eEvtMouseLeftButtonUp", 4},
	{"eEvtMouseLeftButtonHold", 5},
	{"eEvtMouseLeftButtonHolding", 6},
	{"eEvtMouseRightButtonDoubleClick", 7},
	{"eEvtMouseRightButtonDown", 8},
	{"eEvtMouseRightButtonUp", 9},
	{"eEvtMouseMiddleButtonDown", 10},
	{"eEvtMouseMiddleButtonUp", 11},
	{"eEvtMouseWheelUp", 12},
	{"eEvtMouseWheelDown", 13},
	{"eEvtMultiGesture", 14},
	{"eEvtDollarGesture", 15},
	{"eEvtTouchDown", 16},
	{"eEvtTouchUp", 17},
	{"eEvtTouchMove", 18},
	{"eEvtKeyUp", 2},
	{"eEvtKeyDown", 1},
	{"eEvtKeyTextInput", 3},
	{"eEvtControllerKeyUp", 5},
	{"eEvtControllerKeyDown", 4},
	{"eEvtControllerAxis", 6},
	{"eMsgControllerConnected", 7},
	{"eMsgControllerDisconnected", 8},
	{"eMsgControllerRemapped", 9},
	{"eKeyModLShift", 1},
	{"eKeyModRShift", 2},
	{"eKeyModLCtrl", 64},
	{"eKeyModRCtrl", 128},
	{"eKeyModLAlt", 256},
	{"eKeyModRAlt", 512},
	{"eKeyModLGui", 1024},
	{"eKeyModRGui", 2048},
	{"eKeyModNum", 4096},
	{"eKeyModCaps", 8192},
	{"eKeyModMode", 16384},
	{"eKeyModCtrl", 192},
	{"eKeyModShift", 3},
	{"eKeyModAlt", 768},
	{"eKeyModGui", 3072},
	{"eKeyReturn", 13},
	{"eKeyEscape", 27},
	{"eKeyBackspace", 8},
	{"eKeyTab", 9},
	{"eKeySpace", 32},
	{"easeBackIn", 0},
	{"easeBackOut", 1},
	{"easeBackInOut", 2},
	{"easeBounceIn", 3},
	{"easeBounceOut", 4},
	{"easeBounceInOut", 5},
	{"easeCircIn", 6},
	{"easeCircOut", 7},
	{"easeCircInOut", 8},
	{"easeCubicIn", 9},
	{"easeCubicOut", 10},
	{"easeCubicInOut", 11},
	{"easeElasticIn", 12},
	{"easeElasticOut", 13},
	{"easeElasticInOut", 14},
	{"easeLinearIn", 15},
	{"easeLinearOut", 16},
	{"easeLinearInOut", 17},
	{"easeNoneIn", 18},
	{"easeNoneOut", 19},
	{"easeNoneInOut", 20},
	{"easeQuadIn", 21},
	{"easeQuadOut", 22},
	{"easeQuadInOut", 23},
	{"easeQuartIn", 24},
	{"easeQuartOut", 25},
	{"easeQuartInOut", 26},
	{"easeQuintIn", 27},
	{"easeQuintOut", 28},
	{"easeQuintInOut", 29},
	{"easeSineIn", 30},
	{"easeSineOut", 31},
	{"easeSineInOut", 32},
};

} // End of anonymous namespace

void SetEnums() {
	for (const EnumConstant &constant : kEnumConstants) {
		lua_pushnumber(L, constant.value);
		lua_setglobal(L, constant.name);
	}
}

} // End of namespace Visionnaire
