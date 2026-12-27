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

#ifndef VISIONNAIRE_GRAPHICSLIB_SOFTWARE_GRAPHICS_H
#define VISIONNAIRE_GRAPHICSLIB_SOFTWARE_GRAPHICS_H

// A graphics backend that draws into a picture in memory, for running the game without a window (the tests, the
// checks of the real data): TGraphicsInterface with a software renderer in place of the OpenGL backend.

#include "common/hash-ptr.h"
#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/graphicslib/graphics.h"

namespace Visionnaire {

class TSoftwareGraphics : public TGraphicsInterface {
public:
	typedef void (*ShownCallback)(const TSoftwareGraphics &graphics);

	TSoftwareGraphics(int width, int height);

	bool CreateSprite(TSpriteHandle **sprite, const char *data, int width, int height, int bytesPerPixel, int pitch,
	                  bool flag) override;
	void OnSpriteHandleReleased(TSpriteHandle *handle) override;

	void Draw(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha, bool mirrored,
	          const unsigned int &color, int shader, float rotation, const wxPoint &rotationCenter, float scaleX, float scaleY,
	          int matrixId) override;
	void DrawWithLightMap(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha, bool mirrored,
	                      void *lightMap, const wxPoint &offset) override;
	void DrawBox(const wxRect &rect, unsigned int color, float alpha) override;
	void DrawLine(const wxPoint &from, const wxPoint &to, unsigned int color, float alpha) override;
	void SetOffset(float x, float y) override;
	void AfterDrawScene(bool a, bool b) override;
	void Swap() override;
	bool ReadScreen(Std::vector<unsigned char> &rgb, int &width, int &height) override;

	int GetFrameWidth() const {
		return _frameWidth;
	}
	int GetFrameHeight() const {
		return _frameHeight;
	}
	/** The frame that was shown last (Swap()), RGBA, `GetFrameWidth()` pixels to a line. */
	const Std::vector<uint8> &GetFrame() const {
		return _shown;
	}
	/** The frame so far (what is drawn since the last Swap()). */
	const Std::vector<uint8> &GetCurrentFrame() const {
		return _frame;
	}
	/** How many pictures were drawn in the last frame that was shown. */
	int GetDrawnCount() const {
		return _shownDrawn;
	}
	/** Without rendering the sprites are kept and the draw calls are counted but no pixels are made (a run that only plays the game). */
	void SetRendering(bool rendering) {
		_rendering = rendering;
	}
	/** Called when a frame is shown (the frames of a transition too, which are drawn inside one call of the game). */
	void SetShownCallback(ShownCallback callback) {
		_onShown = callback;
	}
	/** Writes the last frame that was shown as a PNG, made `reduce` times smaller (1: as it is). */
	bool SavePNG(const char *path, int reduce = 1) const;

private:
	struct Pixels {
		int width = 0;
		int height = 0;
		Std::vector<uint8> rgba;
	};

	void blend(int x, int y, float r, float g, float b, float a);

	int _frameWidth;
	int _frameHeight;
	Std::vector<uint8> _frame;
	Std::vector<uint8> _shown;
	Std::unordered_map<TSpriteHandle *, Pixels> _sprites;
	float _offsetX = 0.0f;
	float _offsetY = 0.0f;
	int _drawn = 0;
	bool _dirty = false;
	bool _rendering = true;
	ShownCallback _onShown = nullptr;
	int _shownDrawn = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_SOFTWARE_GRAPHICS_H
