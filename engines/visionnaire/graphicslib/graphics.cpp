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

#include "common/events.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/visionnaire.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/utils/easing.h"
#include "visionnaire/utils/t_signal_data.h"
#include "visionnaire/utils/t_signal_slot.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/utils/tween.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"

namespace Visionnaire {

TGraphicsInterface *graphics = nullptr;

int defaultShader = 0;

TGraphicsInterface::TGraphicsInterface() {
	_matrix.Identity();
}

TGraphicsInterface::~TGraphicsInterface() {
	ClearCache();
	delete _preloadedPicManager;
	delete _snapshot;
}

void TGraphicsInterface::ShowSurface(const Graphics::ManagedSurface &surface) {
	g_engine->showFrame(surface);
}

bool TGraphicsInterface::GetTransform(FloatRect &dest, float offsetX, float offsetY, float rotation,
                                      const wxPoint &rotationCenter, float scaleX, float scaleY, int matrixId, float (&m)[9]) {
	const float centerX = rotationCenter.x < 0 ? dest.x + dest.width / 2.0f : static_cast<float>(rotationCenter.x) + offsetX;
	const float centerY = rotationCenter.y < 0 ? dest.y + dest.height / 2.0f : static_cast<float>(rotationCenter.y) + offsetY;

	if (scaleX == 0.0f)
		scaleX = 1.0f;
	if (scaleY == 0.0f)
		scaleY = 1.0f;

	if (scaleX != 1.0f) {
		dest.x = centerX + (dest.x - centerX) * scaleX;
		dest.width *= scaleX;
	}
	if (scaleY != 1.0f) {
		dest.y = centerY + (dest.y - centerY) * scaleY;
		dest.height *= scaleY;
	}

	const float cosine = cosf(rotation);
	const float sine = sinf(rotation);
	const float turned[9] = {
		dest.width * cosine, -dest.height * sine, centerX + (dest.x - centerX) * cosine - (dest.y - centerY) * sine,
		dest.width * sine, dest.height * cosine, centerY + (dest.x - centerX) * sine + (dest.y - centerY) * cosine,
		0.0f, 0.0f, 1.0f
	};

	memcpy(m, turned, sizeof(turned));

	if (!matricesActive || matrixId == 0 || matrix1->size() != 9)
		return rotation == 0.0f;

	// (the scripts have the columns of the matrix one after the other)
	float product[9];

	for (int row = 0; row < 3; row++) {
		for (int column = 0; column < 3; column++)
			product[row * 3 + column] = (*matrix1)[row] * m[column] + (*matrix1)[row + 3] * m[column + 3] + (*matrix1)[row + 6] * m[column + 6];
	}

	memcpy(m, product, sizeof(product));
	dest = FloatRect(m[2], m[5], m[0], m[4]);
	return m[1] == 0.0f && m[3] == 0.0f && m[6] == 0.0f && m[7] == 0.0f && m[8] == 1.0f;
}

void TGraphicsInterface::MultiplyByMatrix1() {
	if (!matricesActive || matrix1->size() != 9)
		return;

	const Std::vector<float> &m = *matrix1;
	TMatrix4 other;

	other._m[0] = m[0];
	other._m[1] = m[1];
	other._m[2] = 0.0f;
	other._m[3] = m[2];
	other._m[4] = m[3];
	other._m[5] = m[4];
	other._m[6] = 0.0f;
	other._m[7] = m[5];
	other._m[8] = 0.0f;
	other._m[9] = 0.0f;
	other._m[10] = 1.0f;
	other._m[11] = 0.0f;
	other._m[12] = m[6];
	other._m[13] = m[7];
	other._m[14] = 0.0f;
	other._m[15] = m[8];

	_matrix = other * _matrix;
}

void TGraphicsInterface::SetOffset(float /*x*/, float /*y*/) {
}

void TGraphicsInterface::Draw(TParticleSystem &/*system*/, bool /*first*/, bool /*second*/) {
}

void ShaderCallback(int /*shader*/, TVisObjRef */*ref*/) {
}

// The calls of the sprite cache, passed on.
bool TGraphicsInterface::RemoveFromCache(const wxString &name) {
	return _spriteCache.RemoveFromCache(name);
}

void TGraphicsInterface::AddToCache(const wxString &name, TSpriteHandle *sprite) {
	_spriteCache.AddToCache(name, sprite);
}

void TGraphicsInterface::PrintCacheContents(Std::list<wxString> &lines) {
	_spriteCache.PrintCacheContents(lines);
}

void TGraphicsInterface::ClearCache() {
	_spriteCache.Clear();
}

TPictureMemBlock *TGraphicsInterface::GetMainMemBlock() {
	return nullptr;
}

TPictureMEM *TGraphicsInterface::GetSnapshotForSavegame() {
	return _snapshotMade ? _snapshot : nullptr;
}

TPictureMemBlock *TGraphicsInterface::GetLightMapMemBlock() {
	return nullptr;
}

TPreloadedPicManager *TGraphicsInterface::GetPreloadedPicManager() {
	if (!_preloadedPicManager)
		_preloadedPicManager = new TPreloadedPicManager();
	return _preloadedPicManager;
}

bool TGraphicsInterface::ReadScreen(Std::vector<unsigned char> &/*rgb*/, int &/*width*/, int &/*height*/) {
	return false;
}

// The pixels are given to a picture (a buffer of its own: the original's go to its main memory block): 3 bytes to a pixel, red first.
static bool fillPicture(TPictureMEM &picture, const Std::vector<unsigned char> &rgb, int width, int height) {
	if (width <= 0 || height <= 0 || rgb.size() < static_cast<size_t>(width) * height * 3)
		return false;

	picture.ClearMemData();

	char *copy = new char[rgb.size()];

	memcpy(copy, rgb.data(), rgb.size());
	picture.SetMemoryData(copy, width, height, false, true, true);
	return true;
}

bool TGraphicsInterface::CaptureScreen(TPictureIO &picture) {
	Std::vector<unsigned char> rgb;
	int width = 0;
	int height = 0;

	if (!ReadScreen(rgb, width, height))
		return false;

	return fillPicture(picture, rgb, width, height);
}

// A kept snapshot is not replaced by one that is not to be kept; else the picture of the game is read and put in
// the picture of the snapshot, which is kept when asked.
void TGraphicsInterface::MakeSnapshotForSavegame(bool keep) {
	if (_snapshotKept && !keep)
		return;

	Std::vector<unsigned char> rgb;
	int width = 0;
	int height = 0;

	if (ReadScreen(rgb, width, height)) {
		if (!_snapshot)
			_snapshot = new TPictureMEM();

		_snapshotMade = fillPicture(*_snapshot, rgb, width, height);
	}

	if (keep)
		_snapshotKept = true;
}

// The picture is let go, unless it is kept and `keep` is false; `keep` ends the keeping.
void TGraphicsInterface::ClearSnapshotForSavegame(bool keep) {
	if (_snapshotKept && !keep)
		return;

	if (_snapshot)
		_snapshot->ClearMemData();

	_snapshotMade = false;

	if (keep)
		_snapshotKept = false;
}

void TGraphicsInterface::CalculateDisplayedArea(const wxSize &windowSize, const wxSize &/*renderSize*/,
        wxRect *displayedArea) {
	// TODO: the GL backend keeps the aspect ratio; here the whole window is used.
	displayedArea->x = 0;
	displayedArea->y = 0;
	displayedArea->width = windowSize.width;
	displayedArea->height = windowSize.height;
}

void TGraphicsInterface::DrawBox(const wxRect &/*rect*/, unsigned int /*color*/, float /*alpha*/) {
}

void TGraphicsInterface::DrawLine(const wxPoint &/*from*/, const wxPoint &/*to*/, unsigned int /*color*/, float /*alpha*/) {
}

bool TGraphicsInterface::InitGraphics(const wxSize &windowSize, wxSize &pictureSize, wxRect *displayedArea) {
	CalculateDisplayedArea(windowSize, pictureSize, displayedArea);
	return true;
}

void TGraphicsInterface::ToggleWindowMode() {
}

bool TGraphicsInterface::SetWindowSize(int /*width*/, int /*height*/) {
	return true;
}

bool TGraphicsInterface::IsFullscreen() {
	return false;
}

TSpriteHandle *TGraphicsInterface::GetSpriteFromCache(const wxString &name) {
	return _spriteCache.GetSprite(name);
}

// The handle is deleted (with its parts; the texture of the backend is the backend's to free before).
void TGraphicsInterface::OnSpriteHandleReleased(TSpriteHandle *handle) {
	delete handle;
}

void TGraphicsInterface::FinishDraw() {
}

bool TGraphicsInterface::CreateSprite(TSpriteHandle **sprite, const char */*data*/, int width, int height, int bytesPerPixel,
                                      int /*pitch*/, bool /*flag*/) {
	TSpriteHandle *handle = new TSpriteHandle();

	handle->width = width;
	handle->height = height;
	handle->SetMemorySize(width * height * bytesPerPixel);
	*sprite = handle;
	return true;
}

void TGraphicsInterface::Draw(TSpriteHandle */*sprite*/, const wxRect &/*sourceRect*/, const FloatRect &/*destRect*/,
                              float /*alpha*/, bool /*mirrored*/, const unsigned int &/*color*/, int /*shader*/,
                              float /*rotation*/, const wxPoint &/*rotationCenter*/, float /*scaleX*/, float /*scaleY*/,
                              int /*matrixId*/) {
}

void TGraphicsInterface::DrawWithLightMap(TSpriteHandle */*sprite*/, const wxRect &/*sourceRect*/,
                                          const FloatRect &/*destRect*/, float /*alpha*/, bool /*mirrored*/,
                                          void */*lightMap*/, const wxPoint &/*offset*/) {
}

void TGraphicsInterface::BeginBatch() {
}

void TGraphicsInterface::EndBatch() {
}

int TGraphicsInterface::GetSpriteMemSize(TSpriteHandle *handle) const {
	return handle->GetMemorySize();
}

void TGraphicsInterface::RemoveTransparentEdges(int &left, int &top, int &width, int &height, int pitch, int originY,
                                                int originX, const char *rgba) {
	auto opaque = [&](int row, int column) {
		return rgba[((originY + row) * pitch + originX + column) * 4 + 3] != 0;
	};

	// (the first pixel of the picture decides if the top and the left are looked at)
	if (rgba[3] == 0) {
		// the top: the first line that has something in it (none: all of them are taken off)
		for (int row = 0; row < height; row++) {
			bool found = false;

			for (int column = 0; column < width && !found; column++)
				found = opaque(row, column);

			if (found) {
				top = row;
				break;
			}

			top = row;

			if (row == height - 1)
				top = height;
		}

		height -= top;

		if (height <= 0)
			return;

		// the left: the first column that has something in it
		if (width > 0) {
			for (int column = 0; column < width; column++) {
				bool found = false;

				for (int row = top; row < top + height && !found; row++)
					found = opaque(row, column);

				if (found) {
					left = column;
					break;
				}

				left = column;

				if (column == width - 1)
					left = width;
			}
		}

		width -= left;
	}

	if (height <= 0 || width <= 0)
		return;

	// the bottom
	int lastRow = height + top - 1;
	int cutBottom = 0;

	if (lastRow > 0) {
		for (;;) {
			bool found = false;

			for (int column = left; column < left + width && !found; column++)
				found = opaque(lastRow - cutBottom, column);

			if (found)
				break;

			// (the original's mistake, see the header)
			if (left == 1)
				break;

			cutBottom++;

			if (cutBottom == lastRow)
				break;
		}
	}

	int oldHeight = height;

	height = oldHeight - cutBottom;

	// the right
	int lastColumn = left + width - 1;
	int cutRight = 0;

	if (lastColumn > 0) {
		for (;;) {
			bool found = false;

			for (int row = top; row < top + height && !found; row++)
				found = opaque(row, lastColumn - cutRight);

			if (found)
				break;

			cutRight++;

			if (cutRight == lastColumn)
				break;
		}
	}

	width -= cutRight;
}

// The same for a whole picture of the width `width`.
void TGraphicsInterface::RemoveTransparentEdges(int &left, int &top, int &width, int &height, const char *rgba) {
	RemoveTransparentEdges(left, top, width, height, width, 0, 0, rgba);
}

void TGraphicsInterface::BeforeDrawScene(bool /*a*/, int /*b*/) {
}

void TGraphicsInterface::AfterDrawScene(bool /*a*/, bool /*b*/) {
}

void TGraphicsInterface::Swap() {
}

void TGraphicsInterface::SetDirectToScreen() {
}

// The frames of the transitions are made in this loop and nowhere else.
void TGraphicsInterface::FadeIn(int effect, int time, TSpriteHandle *first, TSpriteHandle *second, TSignalSlot *sound,
                                TSignalSlot *game) {
	TTimer timer;
	TSignalData signal;
	TSignalData result;
	const float duration = (float)time;
	const wxRect screen{0, 0, _surfaceWidth, _surfaceHeight};

	signal.type = kSignalSoundFade;
	signal.value = 0;

	// the game goes on and is drawn
	auto step = [&]() {
		TSignalData update;
		TSignalData draw;

		update.type = kSignalGameEvent;
		game->Signal(update, result);
		draw.type = kSignalDraw;
		game->Signal(draw, result);
	};
	// the input that comes in the meantime is for the game, after the transition
	Common::Array<Common::Event> events;
	// the frame is shown (the backend says whether it drew something for the effect)
	auto show = [&]() {
		Common::Event event;

		AfterDrawScene(true, !_fadeDrawn);

		while (g_system->getEventManager()->pollEvent(event))
			events.push_back(event);

		g_system->delayMillis(10);
	};
	// the sounds go on
	auto sounds = [&]() {
		if (sound) {
			signal.type = kSignalSoundFade;
			sound->Signal(signal, result);
		}
	};

	switch (effect) {
	case 1:
	case 2:
		if (effect == 1) {
			// the scene is drawn once, and covered
			g_loadingScreenLock.Enter();
			BeforeDrawScene(true, 0);
			AfterDrawScene(true, true);
			BeforeDrawScene(true, 0);
			step();
			FinishDraw();
			DrawBox(screen, 0, 1.0f);
			show();
			g_loadingScreenLock.Leave();
		}

		timer.SetTime();

		do {
			float alpha = (float)timer.GetTime() / duration;

			alpha = (effect == 1) ? MAX(0.0f, 1.0f - alpha) : MIN(1.0f, alpha);

			g_loadingScreenLock.Enter();
			BeforeDrawScene(true, 0);
			step();
			FinishDraw();
			DrawBox(screen, 0, alpha);
			show();
			lastFrameEnd = g_system->getMillis();
			g_loadingScreenLock.Leave();
		} while (timer.GetTime() < time && !SHOULD_QUIT);

		if (effect == 2) {
			g_loadingScreenLock.Enter();
			BeforeDrawScene(true, 0);
			DrawBox(screen, 0, 1.0f);
			AfterDrawScene(true, true);
			g_loadingScreenLock.Leave();
		}
		break;
	case 4:
	case 11:
		g_loadingScreenLock.Enter();
		timer.SetTime();

		do {
			float progress = (float)timer.GetTime() / duration;

			if (progress < 0.0f)
				progress = 0.0f;

			_fadeProgress = progress;
			_fadeAux = 0;
			_fadeEffect = effect;
			BeforeDrawScene(true, 0);
			step();
			sounds();
			show();
			lastFrameEnd = g_system->getMillis();
		} while (timer.GetTime() < time && !SHOULD_QUIT);

		g_loadingScreenLock.Leave();
		break;
	case 5:
	case 6: {
		// the same, the progress eased in and out
		Tween tween(0.0, 1.0, (double)duration, Easing::QuadInOut, false, false);
		double last = 0.0;

		timer.SetTime();

		do {
			g_loadingScreenLock.Enter();
			BeforeDrawScene(true, 0);
			tween.Update((float)((double)timer.GetTime() - last));
			_fadeAux = 0;
			_fadeEffect = effect;
			_fadeProgress = (float)tween.GetValue();
			last = (double)timer.GetTime();

			TSignalData update;
			TSignalData draw;
			TSignalData interfaces;

			update.type = kSignalGameEvent;
			game->Signal(update, result);
			draw.type = kSignalDraw;
			game->Signal(draw, result);
			interfaces.type = kSignalDrawInterfaces;
			game->Signal(interfaces, result);
			sounds();
			show();
			lastFrameEnd = g_system->getMillis();
			g_loadingScreenLock.Leave();
		} while (timer.GetTime() < time && !SHOULD_QUIT);
		break;
	}
	case 8:
	case 9: {
		// an iris: a black picture with a round hole in the middle (made here) is drawn bigger or smaller over the scene
		const int maskSize = 256;
		Std::vector<char> mask((size_t)maskSize * maskSize * 4);
		size_t at = 0;

		for (int y = 127; y >= -128; y--) {
			for (int x = 127; x >= -128; x--) {
				const bool outside = (x * x + y * y > 0x3F00);

				mask[at++] = 0;
				mask[at++] = 0;
				mask[at++] = 0;
				mask[at++] = outside ? (char)0xFF : 0;
			}
		}

		TSpriteHandle *sprite = nullptr;

		g_loadingScreenLock.Enter();

		if (CreateSprite(&sprite, mask.data(), maskSize, maskSize, 4, maskSize * 4, true)) {
			g_loadingScreenLock.Leave();
			timer.SetTime();

			const int centreX = _surfaceWidth / 2;
			const int centreY = _surfaceHeight / 2;
			const float biggest = (float)_surfaceWidth * 1.2f;
			const int biggestHalf = (int)biggest / 2;
			const wxRect source{0, 0, maskSize, maskSize};

			do {
				g_loadingScreenLock.Enter();

				int size;

				if (effect == 8)
					size = (int)(biggest - (float)timer.GetTime() / duration * biggest);
				else
					size = (int)((float)timer.GetTime() / duration * biggest);

				int half = 0;

				if (size >= 0) {
					half = size >> 1;

					if ((float)size > biggest)
						half = biggestHalf;
				}

				wxRect iris;

				iris.x = centreX - half;
				iris.y = centreY - half;
				iris.width = half * 2;
				iris.height = half * 2;

				BeforeDrawScene(true, 0);
				step();

				FloatRect target;
				const unsigned int white = 0xFFFFFFFF;
				const wxPoint noCentre{-1, -1};

				target.x = (float)iris.x;
				target.y = (float)iris.y;
				target.width = (float)iris.width;
				target.height = (float)iris.height;
				Draw(sprite, source, target, 1.0f, false, white, -1, 0.0f, noCentre, 1.0f, 1.0f, 1);

				// the rest of the screen is black
				if (iris.GetTop() > 0)
					DrawBox(wxRect{0, 0, _surfaceWidth, iris.GetTop()}, 0, 1.0f);

				if (iris.GetBottom() < _surfaceHeight)
					DrawBox(wxRect{0, iris.GetBottom(), _surfaceWidth, _surfaceHeight - iris.GetBottom()}, 0, 1.0f);

				if (iris.GetLeft() > 0)
					DrawBox(wxRect{0, 0, iris.GetLeft(), _surfaceHeight}, 0, 1.0f);

				if (iris.GetRight() < _surfaceWidth)
					DrawBox(wxRect{iris.GetRight(), 0, _surfaceWidth - iris.GetRight(), _surfaceHeight}, 0, 1.0f);

				show();
				lastFrameEnd = g_system->getMillis();
				g_loadingScreenLock.Leave();
			} while (timer.GetTime() < time && !SHOULD_QUIT);

			if (effect == 8) {
				g_loadingScreenLock.Enter();
				BeforeDrawScene(true, 0);
				AfterDrawScene(true, true);
				g_loadingScreenLock.Leave();
			}

			g_loadingScreenLock.Enter();
			OnSpriteHandleReleased(sprite);
			g_loadingScreenLock.Leave();
		} else {
			g_loadingScreenLock.Leave();
		}
		break;
	}
	case 3:
		x_assert(false, "false", "/home/simon/Documents/jenkins/branchPillars/src/graphicslib/graphics.cpp", 0x208);
		break;
	case 7:
		x_assert(false, "false", "/home/simon/Documents/jenkins/branchPillars/src/graphicslib/graphics.cpp", 0x2A9);
		break;
	default:
		break;
	}

	for (const Common::Event &event : events)
		g_system->getEventManager()->pushEvent(event);

	if (sound) {
		signal.type = kSignalSoundFade;
		signal.value = 1;
		sound->Signal(signal, result);
	}

	if (first)
		OnSpriteHandleReleased(first);

	if (second)
		OnSpriteHandleReleased(second);
}

void TGraphicsInterface::SetFilters(TInterpolationEnum /*a*/, TInterpolationEnum /*b*/) {
}

void TGraphicsInterface::PreallocateTextures(int /*count*/) {
}

void TGraphicsInterface::SetCacheSize(int size) {
	_spriteCache.SetCacheSize(size);
}

int TGraphicsInterface::GetCacheSpriteCount() const {
	return static_cast<int>(_spriteCache.GetSpriteCount());
}

bool TGraphicsInterface::UpdateCache() {
	return _spriteCache.UpdateCache();
}

} // End of namespace Visionnaire
