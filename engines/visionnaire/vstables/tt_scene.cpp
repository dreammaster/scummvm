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

#include "visionnaire/vstables/tt_scene.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/e_command.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// The command 11: not in eCommand (TGAction does nothing for it), but a sound of the scene as well.
static const int kCommandSoundOld = 11;

wxRect TTScene::GetLoadingRect() {
	TVList points;
	wxPoint first{-1, -1};
	wxPoint second{-1, -1};

	GetLinks(kScenePoints, TypeOrder::kValue3, points);
	if (points.size() > 0)
		first = *points.at(0)->GetPoint(kPointPosition);
	if (points.size() > 1)
		second = *points.at(1)->GetPoint(kPointPosition);

	// (the second point goes into the width and the height: the original does not make a rectangle of the two)
	wxRect rect;

	rect.x = first.x;
	rect.y = first.y;
	rect.width = second.x;
	rect.height = second.y;
	return rect;
}

wxString TTScene::GetNameLanguage() const {
	if (IsEmpty())
		return wxString();

	TTText name(GetLink(kSceneName));

	return name.GetTextString();
}

void TTScene::GetSoundsOnScene(Std::vector<TCharHolder> &sounds) const {
	TVList actions;
	TVList parts;

	sounds.clear();
	GetLinks(kSceneActions, TypeOrder::kValue0, actions);

	for (TVisionaireObject *action : actions) {
		action->GetLinks(kActionActionParts, TypeOrder::kValue0, parts);

		for (TVisionaireObject *part : parts) {
			int command = part->GetInt(kActionPartCommand);

			if (command != kCommandSceneMusic && command != kCommandPlaySound && command != kCommandLoopSound &&
			    command != kCommandSetWalkingSound && command != kCommandSoundOld)
				continue;

			wxFileName path = part->GetPath(kActionPartPath);

			if (path.IsOk())
				sounds.push_back(TCharHolder(path.GetFullPath()));
		}
	}
}

} // End of namespace Visionnaire
