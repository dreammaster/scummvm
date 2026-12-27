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

#ifndef VISIONNAIRE_GRAPHICSLIB_PRELOADED_PIC_MANAGER_H
#define VISIONNAIRE_GRAPHICSLIB_PRELOADED_PIC_MANAGER_H

#include "common/std/vector.h"

namespace Visionnaire {

class TPictureIO;

class TPreloadedPicManager {
public:
	/** Pause() and Continue() stop and restart the background loader around the loading of the game. */
	void Pause();
	void Continue();
	void StopPreloading(TPictureIO *picture);
	void ReleasePicture(TPictureIO *picture);
	void PreloadPicture(TPictureIO *picture);
	void StopPreloading(Std::vector<TPictureIO *> &pictures);
	void PreloadPictures(Std::vector<TPictureIO *> pictures);
	bool HasQueuedPictures() const;
	Std::vector<TPictureIO *> GetPreloadedPictures();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_PRELOADED_PIC_MANAGER_H
