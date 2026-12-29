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

#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"

#include "visionnaire/metaengine.h"
#include "visionnaire/detection.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the original save/load screens instead of the ScummVM ones"),
			"original_menus",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

} // End of namespace Visionnaire

const char *VisionnaireMetaEngine::getName() const {
	return "visionnaire";
}

const ADExtraGuiOptionsMap *VisionnaireMetaEngine::getAdvancedExtraGuiOptions() const {
	return Visionnaire::optionsList;
}

Common::Error VisionnaireMetaEngine::createInstance(OSystem *syst, Engine **engine, const Visionnaire::VisionnaireGameDescription *desc) const {
	*engine = new Visionnaire::VisionnaireEngine(syst, desc);
	return Common::kNoError;
}

bool VisionnaireMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) ||
		(f == kSupportsLoadingDuringStartup);
}

Common::String VisionnaireMetaEngine::getSavegameFile(int saveGameIdx, const char *target) const {
	if (!target)
		target = getName();

	if (saveGameIdx == kSavegameFilePattern)
		return Common::String::format("%s-savegame##.dat", target);

	return Common::String::format("%s-savegame%02d.dat", target, saveGameIdx);
}

SaveStateList VisionnaireMetaEngine::listSaves(const char *target) const {
	const Common::StringArray files = g_system->getSavefileManager()->listSavefiles(getSavegameFilePattern(target));
	SaveStateList saves;

	for (const Common::String &file : files) {
		// the number is before ".dat"
		const int slot = atoi(file.c_str() + file.size() - 6);
		const SaveStateDescriptor desc = querySaveMetaInfos(target, slot);

		if (desc.getSaveSlot() != -1)
			saves.push_back(desc);
	}

	Common::sort(saves.begin(), saves.end(), SaveStateDescriptorSlotComparator());
	return saves;
}

// The game's own menu is on the screen when it saves: the picture taken on entering it is shown instead
void VisionnaireMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	using namespace Visionnaire;

	TPictureMEM *snapshot = nullptr;

	if (g_pGameControl && graphics &&
	        static_cast<TGameControl *>(g_pGameControl)->GetScene()->GetRef().GetBool(kSceneIsMenu))
		snapshot = graphics->GetSnapshotForSavegame();

	// (else the frame that was shown last: an OpenGL screen cannot be read by the usual way)
	Std::vector<unsigned char> rgb;
	int frameWidth = 0;
	int frameHeight = 0;

	if (!snapshot && graphics && graphics->ReadScreen(rgb, frameWidth, frameHeight)) {
		const int width = 160;
		const int height = width * frameHeight / frameWidth;

		thumb.create(width, height, Graphics::PixelFormat::createFormatRGBA32());

		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				const byte *pixel = &rgb[static_cast<size_t>(y * frameHeight / height * frameWidth + x * frameWidth / width) * 3];

				thumb.setPixel(x, y, thumb.format.RGBToColor(pixel[0], pixel[1], pixel[2]));
			}
		}
		return;
	}

	if (!snapshot || snapshot->GetMemWidth() <= 0 || snapshot->GetMemHeight() <= 0) {
		MetaEngine::getSavegameThumbnail(thumb);
		return;
	}

	const int width = 160;
	const int height = width * snapshot->GetMemHeight() / snapshot->GetMemWidth();

	thumb.create(width, height, Graphics::PixelFormat::createFormatRGBA32());

	for (int y = 0; y < height; y++) {
		const char *line = snapshot->GetLine(y * snapshot->GetMemHeight() / height);

		for (int x = 0; x < width; x++) {
			byte r, g, b, a = 255;

			snapshot->GetPixel(line + 3 * (x * snapshot->GetMemWidth() / width), r, g, b, a);
			thumb.setPixel(x, y, thumb.format.RGBToColor(r, g, b));
		}
	}
}

#if PLUGIN_ENABLED_DYNAMIC(VISIONNAIRE)
REGISTER_PLUGIN_DYNAMIC(VISIONNAIRE, PLUGIN_TYPE_ENGINE, VisionnaireMetaEngine);
#else
REGISTER_PLUGIN_STATIC(VISIONNAIRE, PLUGIN_TYPE_ENGINE, VisionnaireMetaEngine);
#endif
