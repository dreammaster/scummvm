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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_LOADING_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_LOADING_CONTROL_H

#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/t_paint_control.h"

namespace Visionnaire {

struct SLoadingScreen;

class TLoadingControl : public TPaintControl {
public:
	void Init(SLoadingScreen &screen, TSoundManager *soundManager);
	void UpdateStatus(int current, int total);
	void EndLoading(TSoundManager *soundManager);
	void Draw() override;

private:
	wxRect _totalRect;
	wxRect _fillRect;
	wxPoint _fillOrigin;
	// Real meaning/name not resolved.
	bool _progressFillsForward = false;
	TPictureIO _progressBarPic;
	TPictureIO _backgroundPic;
	wxFileName _soundPath;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_LOADING_CONTROL_H
