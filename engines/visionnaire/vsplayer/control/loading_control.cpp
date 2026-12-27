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

#include "visionnaire/vsplayer/control/loading_control.h"

#include "visionnaire/vsplayer/control/master_control.h"

namespace Visionnaire {

// The picture of the screen is loaded and put in the middle of the window, the sound starts, the bar is loaded
// and put in the screen's place for it, and the part of it that is drawn is the whole (the bar that fills starts
// with none of it).
void TLoadingControl::Init(SLoadingScreen &screen, TSoundManager *soundManager) {
	_backgroundPic.LoadPicture(screen.background.GetPath(), TPictureIO::eLoadSetting::Normal);

	int offsetX = (screen.windowWidth - _backgroundPic.GetWidth()) / 2;
	int offsetY = (screen.windowHeight - _backgroundPic.GetHeight()) / 2;

	screen.background.SetPosition(wxPoint{offsetX, offsetY}, -1.0f);

	if (soundManager) {
		_soundPath = wxFileName(screen.music);

		if (_soundPath.IsOk()) {
			if (g_engineVersion >= EngineVersion::k503)
				soundManager->Play(_soundPath, TVisObjRef(), 100, 0, true, TSoundTypeEnum::kMusic, 0, 0);
			else
				soundManager->Play(_soundPath, 100, 0, true, TSoundTypeEnum::kMusic, true, 0);
		}
	}

	_progressFillsForward = screen.fillForward;
	_progressBarPic.LoadPicture(screen.status.GetPath(), TPictureIO::eLoadSetting::Normal);

	_totalRect.x = screen.statusPosition.x;
	_totalRect.y = screen.statusPosition.y;
	_totalRect.width = _progressBarPic.GetWidth();
	_totalRect.height = _progressBarPic.GetHeight();
	_fillOrigin = wxPoint{offsetX + _totalRect.GetLeft(), offsetY + _totalRect.GetTop()};
	_progressBarPic.SetPosition(_fillOrigin, -1.0f);
	_fillRect.SetLeft(0);
	_fillRect.SetTop(0);
	_fillRect.SetWidth(_progressFillsForward ? 0 : _progressBarPic.GetWidth());
	_fillRect.SetHeight(_progressBarPic.GetHeight());
}

void TLoadingControl::UpdateStatus(int current, int total) {
	int fillWidth;
	if (_progressFillsForward) {
		fillWidth = static_cast<int>(_totalRect.GetWidth() * static_cast<float>(current) / static_cast<float>(total));
	} else {
		int barWidth = _totalRect.GetWidth();
		fillWidth = static_cast<int>(barWidth * static_cast<float>(total - current) / static_cast<float>(total));
		int newX = _fillOrigin.x + current;
		_progressBarPic.SetPosition(wxPoint{newX, _fillOrigin.y}, 1.0f);
	}
	_fillRect.SetWidth(fillWidth);
}

void TLoadingControl::EndLoading(TSoundManager *soundManager) {
	// Only plays the loading sound here if Init() never got a chance to (soundManager was null there, or the
	// path wasn't valid) - matches EndLoading()'s own "already played" check via the same wxFileName::IsOk()
	// test.
	if (soundManager == nullptr)
		return;
	if (_soundPath.IsOk())
		return;
	soundManager->Play(_soundPath);
}

void TLoadingControl::Draw() {
	SetCurrent();
	_backgroundPic.Draw(1.0f, 0xFFFFFFFF);
	_progressBarPic.DrawWithSrcRect(_fillRect, 1.0f, 0xFFFFFFFF);
}

} // End of namespace Visionnaire
