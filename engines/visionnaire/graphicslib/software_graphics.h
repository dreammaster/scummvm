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

#include "common/hash-ptr.h"
#include "common/hashmap.h"
#include "common/std/vector.h"
#include "graphics/managed_surface.h"
#include "visionnaire/graphicslib/graphics.h"

namespace Visionnaire {

/** Draws into a picture in memory of the size of the game. */
class TSoftwareGraphics : public TGraphicsInterface {
public:
	/** `nearestNeighbor`: pictures that are drawn in another size are not smoothed. */
	TSoftwareGraphics(int width, int height, bool nearestNeighbor = false);
	~TSoftwareGraphics() override;

	void CalculateDisplayedArea(const wxSize &windowSize, const wxSize &renderSize, wxRect *displayedArea) override;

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
	void BeginBatch() override;
	void EndBatch() override;
	void AfterDrawScene(bool a, bool b) override;
	void Swap() override;
	bool ReadScreen(Std::vector<unsigned char> &rgb, int &width, int &height) override;

	/** The frame that was shown last. */
	const Graphics::ManagedSurface &GetFrame() const {
		return _frames[_current ^ 1];
	}

private:
	/** The pixels of a sprite: red, green, blue and alpha, the colours already multiplied by the alpha. */
	struct Pixels {
		int width = 0;
		int height = 0;
		bool opaque = false;
		Std::vector<byte> rgba;
	};
	/** The part of a sprite that is drawn. */
	struct Source {
		const Pixels *pixels;
		int x, y, width, height;
	};
	/** What the parts of the pixels are multiplied by, in 1/65536. */
	struct Tint {
		uint32 factors[4];
		bool none;
	};
	/** The pixels of the sprite that a column or line of the screen takes: `weight` 1/256 of `second`, the rest of `first`. */
	struct Sample {
		int first;
		int second;
		int weight;
	};

	static Tint makeTint(unsigned int color, float alpha);
	static void blend(byte *dest, const byte *source);
	static void applyTint(byte *pixel, const Tint &tint);
	static void mix(byte *result, const Pixels &pixels, const Sample &x, const Sample &y);

	/** Works out which pixels of the source the positions from `start` to `end` of the screen take; false when there are none.
	 *  `start` is moved to the first one that has any. */
	static bool makeSamples(Std::vector<Sample> &samples, int &start, int end, float position, float size, int sourceStart,
	                        int sourceSize, bool mirrored, bool smooth);
	void drawUpright(const Source &source, const FloatRect &dest, const Tint &tint, bool mirrored);
	/** `m` moves the corners of the square from 0, 0 to 1, 1 to the corners of the picture on the screen. */
	void drawTurned(const Source &source, const float *m, const Tint &tint, bool mirrored);
	void fill(Common::Rect rect, unsigned int color, float alpha);

	Graphics::ManagedSurface _frames[2];   // the one that is drawn, and the last one that was shown
	int _current = 0;
	Common::HashMap<TSpriteHandle *, Pixels> _sprites;
	Std::vector<Sample> _columns;
	Std::vector<Sample> _rows;
	float _offsetX = 0.0f;
	float _offsetY = 0.0f;
	bool _nearestNeighbor;
	bool _batch = false;
	bool _dirty = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_SOFTWARE_GRAPHICS_H
