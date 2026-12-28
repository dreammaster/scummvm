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

// The lists that the console prints: each makes the lines of one table, by name.

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/baselib/sort.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

// The order of the lists, by the names of the objects.
static bool cmpName(const TVisionaireObject *left, const TVisionaireObject *right) {
	return left->GetName().Cmp(right->GetName()) < 0;
}

static const char *trueOrFalse(bool value) {
	return value ? "T" : "F";
}

// Table 4. A line of the scene (name, id, menu or playable scene, the brightness in percent), then one of its
// music (the file, the volume, the balance), then an empty one.
void TTScene::PrintScenes(Std::list<wxString> &lines, TVisionaireGame &game) {
	TVList scenes;

	game.GetList(4, scenes, false);

	if (scenes.size() == 0) {
		lines.push_back(wxString("This Game Has No Scenes"));
		return;
	}

	lines.push_back(wxString("All Scenes:"));
	stableSort(scenes.begin(), scenes.end(), cmpName);

	for (TVisionaireObject *object : scenes) {
		TVisObjRef scene(object);
		const char *kind = scene.GetBool(kSceneIsMenu) ? "Menu" : "Playable Scene";

		lines.push_back(wxString(Common::String::format("Scene: \"%s\" (Id: %d), %s, Brightness: %d%%", scene.GetName().mb_str(), PackVisId(scene.GetId()), kind,
		                       scene.GetInt(kSceneBrightness))));
		lines.push_back(wxString(Common::String::format("Background Music: %s, Volume: %d, Balance: %d", scene.GetPath(kSceneBackgroundMusic).GetFullPath().mb_str().c_str(),
		                       scene.GetInt(kSceneMusicVolume), scene.GetInt(kSceneMusicBalance))));
		lines.push_back(wxString());
	}
}

// Table 0. The line of the character (name, id, the scene and its id), the line of whether it is active (T or F)
// and its visibility, an empty one.
void TTCharacter::PrintCharacters(Std::list<wxString> &lines, TVisionaireGame &game) {
	TVList characters;

	game.GetList(0, characters, false);

	if (characters.size() == 0) {
		lines.push_back(wxString("This Game Has No Scenes"));
		return;
	}

	lines.push_back(wxString("All Characters:"));
	stableSort(characters.begin(), characters.end(), cmpName);

	for (TVisionaireObject *object : characters) {
		TVisObjRef character(*object);
		TVisObjRef scene = character.GetLink(kCharacterScene);

		lines.push_back(wxString(Common::String::format("Character: \"%s\" (Id: %d), Current Scene: \"%s\" (Id: %d)", character.GetName().mb_str(),
		                       PackVisId(character.GetId()), scene.GetName().mb_str(), PackVisId(scene.GetId()))));
		lines.push_back(wxString(Common::String::format("Active: %s, Visibility: %d%%", trueOrFalse(character.GetBool(kCharacterActive)),
		                       character.GetInt(kCharacterVisibility))));
		lines.push_back(wxString());
	}
}

// Table 10, a line for each condition with its value (T or F).
void TTCondition::PrintConditions(Std::list<wxString> &lines, TVisionaireGame &game) {
	TVList conditions;

	game.GetList(10, conditions, false);

	if (conditions.size() == 0) {
		lines.push_back(wxString("This Game Has No Conditions"));
		return;
	}

	lines.push_back(wxString("All Conditions:"));
	stableSort(conditions.begin(), conditions.end(), cmpName);

	for (TVisionaireObject *object : conditions) {
		TVisObjRef condition(object);

		lines.push_back(wxString(Common::String::format("Condition: \"%s\" (Id: %d), Value: %s", condition.GetName().mb_str(), PackVisId(condition.GetId()),
		                       trueOrFalse(condition.GetBool(kConditionValue)))));
	}
}

// Table 20, a line for each value with its number.
void TTValue::PrintValues(Std::list<wxString> &lines, TVisionaireGame &game) {
	TVList values;

	game.GetList(20, values, false);

	if (values.size() == 0) {
		lines.push_back(wxString("This Game Has No Values"));
		return;
	}

	lines.push_back(wxString("All Values:"));
	stableSort(values.begin(), values.end(), cmpName);

	for (TVisionaireObject *object : values) {
		TVisObjRef value(object);

		lines.push_back(wxString(Common::String::format("Value: \"%s\" (Id: %d), Value: %d", value.GetName().mb_str(), PackVisId(value.GetId()),
		                       value.GetInt(kValueInt))));
	}
}

} // End of namespace Visionnaire
