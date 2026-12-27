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

#include "visionnaire/vstables/records.h"

#include <vector>

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

bool TTAnimation::IsModelAnimation(const TVisObjRef &animation) {
	TVisObjRef parent = animation.GetParent();

	if (parent.GetId()[3] != 0x11)
		return false;
	return !parent.GetPath(kOutfitModel).GetName().IsEmpty();
}

bool TTAnimation::IsBonesAnimation(const TVisObjRef &animation) {
	TVisObjRef parent = animation.GetParent();

	if (parent.GetId()[3] == 0x11) {
		std::vector<TCharHolder> paths;

		parent.GetPaths(kOutfitModelFiles, paths);
		return !paths.empty();
	}
	if (parent.GetId()[3] == 6)
		return !parent.GetPath(kObjectModel).GetName().IsEmpty();
	return false;
}

// Sets or clears the mirrored flag of every sprite of the animation's sprite list.
void TTAnimation::SetMirrored(bool mirrored) {
	std::vector<TSprite> sprites;

	GetSprites(kAnimationSprites, sprites);
	for (TSprite &sprite : sprites)
		sprite.SetMirrored(mirrored);
	SetValue(kAnimationSprites, sprites, TSendEventEnum::kSendEvent);
}

} // End of namespace Visionnaire
