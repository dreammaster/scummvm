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

#ifndef VISIONNAIRE_DETECTION_H
#define VISIONNAIRE_DETECTION_H

#include "engines/advancedDetector.h"

namespace Visionnaire {

enum VisionnaireDebugChannels {
	kDebugGraphics = 1,
	kDebugPath,
	kDebugScan,
	kDebugFilePath,
	kDebugScript,
};

/** The releases of the original engine whose behaviour differs, oldest first. */
enum class EngineVersion {
	k2009,     ///< The Whispered World
	k425,      ///< 4.2.5: Deponia 2 and 3, The Whispered World Special Edition, Harvey's New Eyes
	k501d2017, ///< 5.0.1 as built in 2017: Deponia 4
	k501d2019, ///< 5.0.1 as built in 2019: Deponia 1, The Pillars of the Earth
	k503,      ///< 5.0.3: The Night of the Rabbit, Anna's Quest, Chains of Satinav
	k53        ///< 5.3.x: Not Another Weekend, Nine Noir Lives, Dude, Where Is My Beer?
};

struct VisionnaireGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);

	ADGameDescription desc;
	EngineVersion engineVersion;
	const char *archivePassword;
};

extern const PlainGameDescriptor visionnaireGames[];

extern const VisionnaireGameDescription gameDescriptions[];

#define GAMEOPTION_ORIGINAL_SAVELOAD GUIO_GAMEOPTIONS1

} // End of namespace Visionnaire

class VisionnaireMetaEngineDetection : public AdvancedMetaEngineDetection<Visionnaire::VisionnaireGameDescription> {
	static const DebugChannelDef debugFlagList[];

public:
	VisionnaireMetaEngineDetection();
	~VisionnaireMetaEngineDetection() override {}

	const char *getName() const override {
		return "visionnaire";
	}

	const char *getEngineName() const override {
		return "Visionnaire";
	}

	const char *getOriginalCopyright() const override {
		return "Visionnaire (C)";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}
};

#endif // VISIONNAIRE_DETECTION_H
