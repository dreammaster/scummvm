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

#include "common/util.h"
#include "visionnaire/graphicslib/software_graphics.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

static const int kBytesPerPixel = 4;

TSoftwareGraphics::TSoftwareGraphics(int width, int height, bool nearestNeighbor) : _nearestNeighbor(nearestNeighbor) {
	for (Graphics::ManagedSurface &frame : _frames) {
		frame.create(width, height, Graphics::PixelFormat::createFormatRGBA32());
		frame.clear(frame.format.RGBToColor(0, 0, 0));
	}

	SetSize(width, height);
	SetSurfaceSize(width, height);
}

TSoftwareGraphics::~TSoftwareGraphics() {
	ClearCache();
}

// ScummVM scales the picture of the game to the window
void TSoftwareGraphics::CalculateDisplayedArea(const wxSize &/*windowSize*/, const wxSize &pictureSize, wxRect *displayedArea) {
	*displayedArea = wxRect(0, 0, pictureSize.width, pictureSize.height);
}

bool TSoftwareGraphics::CreateSprite(TSpriteHandle **sprite, const char *data, int width, int height, int bytesPerPixel, int pitch,
                                     bool flag) {
	if (!TGraphicsInterface::CreateSprite(sprite, data, width, height, bytesPerPixel, pitch, flag))
		return false;

	Pixels &pixels = _sprites[*sprite];

	pixels.width = width;
	pixels.height = height;
	pixels.opaque = (data != nullptr);
	pixels.rgba.resize(static_cast<size_t>(width) * height * kBytesPerPixel);

	if (!data || bytesPerPixel < 3) {
		pixels.opaque = false;
		return true;
	}

	byte *out = pixels.rgba.data();

	for (int y = 0; y < height; y++) {
		const byte *in = reinterpret_cast<const byte *>(data) + static_cast<size_t>(y) * pitch;

		for (int x = 0; x < width; x++, in += bytesPerPixel, out += kBytesPerPixel) {
			out[0] = in[0];
			out[1] = in[1];
			out[2] = in[2];
			out[3] = (bytesPerPixel > 3) ? in[3] : 255;

			if (out[3] != 255)
				pixels.opaque = false;
		}
	}

	return true;
}

void TSoftwareGraphics::OnSpriteHandleReleased(TSpriteHandle *handle) {
	_sprites.erase(handle);
	TGraphicsInterface::OnSpriteHandleReleased(handle);
}

void TSoftwareGraphics::SetOffset(float x, float y) {
	_offsetX = x;
	_offsetY = y;
}

void TSoftwareGraphics::BeginBatch() {
	_batch = true;
}

void TSoftwareGraphics::EndBatch() {
	_batch = false;
}

// The top byte of the colour is not used: the data has colours like 00ABAFB1 for the text.
TSoftwareGraphics::Tint TSoftwareGraphics::makeTint(unsigned int color, float alpha) {
	const float opacity = CLIP(alpha, 0.0f, 1.0f);
	Tint tint;

	for (int i = 0; i < 3; i++)
		tint.factors[i] = static_cast<uint32>(static_cast<float>((color >> (i * 8)) & 0xFF) / 255.0f * opacity * 65536.0f + 0.5f);

	tint.factors[3] = static_cast<uint32>(opacity * 65536.0f + 0.5f);
	tint.none = tint.factors[0] == 65536 && tint.factors[1] == 65536 && tint.factors[2] == 65536 && tint.factors[3] == 65536;
	return tint;
}

inline void TSoftwareGraphics::blend(byte *dest, const byte *source) {
	const uint32 keep = 255 - source[3];

	if (keep == 0) {
		memcpy(dest, source, kBytesPerPixel);
		return;
	}

	// (the frame itself has no transparent parts)
	for (int i = 0; i < 3; i++) {
		const uint32 behind = dest[i] * keep + 128;

		dest[i] = MIN<uint32>(255, source[i] + ((behind + (behind >> 8)) >> 8));
	}
}

inline void TSoftwareGraphics::applyTint(byte *pixel, const Tint &tint) {
	for (int i = 0; i < kBytesPerPixel; i++)
		pixel[i] = (pixel[i] * tint.factors[i] + 32768) >> 16;
}

inline void TSoftwareGraphics::mix(byte *result, const Pixels &pixels, const Sample &x, const Sample &y) {
	const byte *top = &pixels.rgba[static_cast<size_t>(y.first) * pixels.width * kBytesPerPixel];
	const byte *bottom = &pixels.rgba[static_cast<size_t>(y.second) * pixels.width * kBytesPerPixel];
	const int left = x.first * kBytesPerPixel;
	const int right = x.second * kBytesPerPixel;

	for (int i = 0; i < kBytesPerPixel; i++) {
		const int upper = top[left + i] * (256 - x.weight) + top[right + i] * x.weight;
		const int lower = bottom[left + i] * (256 - x.weight) + bottom[right + i] * x.weight;

		result[i] = (upper * (256 - y.weight) + lower * y.weight + 32768) >> 16;
	}
}

bool TSoftwareGraphics::makeSamples(Std::vector<Sample> &samples, int &start, int end, float position, float size, int sourceStart,
                                    int sourceSize, bool mirrored, bool smooth) {
	const int last = sourceStart + sourceSize - 1;

	samples.clear();

	for (int i = start; i < end; i++) {
		float part = (static_cast<float>(i) + 0.5f - position) / size;

		if (part < 0.0f || part >= 1.0f) {
			if (!samples.empty())
				break;

			start = i + 1;
			continue;
		}

		if (mirrored)
			part = 1.0f - part;

		float at = static_cast<float>(sourceStart) + part * static_cast<float>(sourceSize);
		Sample sample;

		if (smooth) {
			at = MAX(static_cast<float>(sourceStart), at - 0.5f);
			sample.first = MIN(last, static_cast<int>(at));
			sample.second = MIN(last, sample.first + 1);
			sample.weight = static_cast<int>((at - static_cast<float>(sample.first)) * 256.0f);
		} else {
			sample.first = sample.second = MIN(last, static_cast<int>(at));
			sample.weight = 0;
		}

		samples.push_back(sample);
	}

	return !samples.empty();
}

void TSoftwareGraphics::drawUpright(const Source &source, const FloatRect &dest, const Tint &tint, bool mirrored) {
	Graphics::ManagedSurface &frame = _frames[_current];
	const Pixels &pixels = *source.pixels;
	const bool sameSize = fabsf(dest.width - static_cast<float>(source.width)) <= 0.5f &&
		fabsf(dest.height - static_cast<float>(source.height)) <= 0.5f;
	const bool smooth = !sameSize && !_nearestNeighbor;
	int left = static_cast<int>(CLIP(floorf(dest.x), 0.0f, static_cast<float>(frame.w)));
	int top = static_cast<int>(CLIP(floorf(dest.y), 0.0f, static_cast<float>(frame.h)));
	const int right = static_cast<int>(CLIP(ceilf(dest.x + dest.width), 0.0f, static_cast<float>(frame.w)));
	const int bottom = static_cast<int>(CLIP(ceilf(dest.y + dest.height), 0.0f, static_cast<float>(frame.h)));

	if (!makeSamples(_columns, left, right, dest.x, dest.width, source.x, source.width, mirrored, smooth) ||
			!makeSamples(_rows, top, bottom, dest.y, dest.height, source.y, source.height, false, smooth))
		return;

	const int width = static_cast<int>(_columns.size());
	// The columns follow each other in the sprite too
	const bool straight = !smooth && !mirrored && _columns[width - 1].first - _columns[0].first == width - 1;

	for (uint row = 0; row < _rows.size(); row++) {
		byte *out = static_cast<byte *>(frame.getBasePtr(left, top + row));

		if (smooth) {
			for (int column = 0; column < width; column++, out += kBytesPerPixel) {
				byte pixel[kBytesPerPixel];

				mix(pixel, pixels, _columns[column], _rows[row]);
				if (!tint.none)
					applyTint(pixel, tint);

				blend(out, pixel);
			}
			continue;
		}

		const byte *line = &pixels.rgba[static_cast<size_t>(_rows[row].first) * pixels.width * kBytesPerPixel];

		if (straight && tint.none && pixels.opaque) {
			memcpy(out, line + _columns[0].first * kBytesPerPixel, width * kBytesPerPixel);
			continue;
		}

		for (int column = 0; column < width; column++, out += kBytesPerPixel) {
			const byte *in = line + _columns[column].first * kBytesPerPixel;

			if (READ_UINT32(in) == 0)
				continue;

			if (tint.none) {
				blend(out, in);
			} else {
				byte pixel[kBytesPerPixel];

				memcpy(pixel, in, kBytesPerPixel);
				applyTint(pixel, tint);
				blend(out, pixel);
			}
		}
	}
}

void TSoftwareGraphics::drawTurned(const Source &source, const float *m, const Tint &tint, bool mirrored) {
	Graphics::ManagedSurface &frame = _frames[_current];
	const Pixels &pixels = *source.pixels;
	float minX = 0.0f, minY = 0.0f, maxX = 0.0f, maxY = 0.0f;

	for (int i = 0; i < 4; i++) {
		const float u = static_cast<float>(i & 1);
		const float v = static_cast<float>(i >> 1);
		const float w = m[6] * u + m[7] * v + m[8];

		if (w <= 0.0f)
			return;

		const float x = (m[0] * u + m[1] * v + m[2]) / w;
		const float y = (m[3] * u + m[4] * v + m[5]) / w;

		minX = i ? MIN(minX, x) : x;
		maxX = i ? MAX(maxX, x) : x;
		minY = i ? MIN(minY, y) : y;
		maxY = i ? MAX(maxY, y) : y;
	}

	const float determinant = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) +
		m[2] * (m[3] * m[7] - m[4] * m[6]);

	if (determinant == 0.0f)
		return;

	// From the screen to the square
	const float inverse[9] = {
		(m[4] * m[8] - m[5] * m[7]) / determinant, (m[2] * m[7] - m[1] * m[8]) / determinant, (m[1] * m[5] - m[2] * m[4]) / determinant,
		(m[5] * m[6] - m[3] * m[8]) / determinant, (m[0] * m[8] - m[2] * m[6]) / determinant, (m[2] * m[3] - m[0] * m[5]) / determinant,
		(m[3] * m[7] - m[4] * m[6]) / determinant, (m[1] * m[6] - m[0] * m[7]) / determinant, (m[0] * m[4] - m[1] * m[3]) / determinant
	};
	const int left = static_cast<int>(CLIP(floorf(minX), 0.0f, static_cast<float>(frame.w)));
	const int top = static_cast<int>(CLIP(floorf(minY), 0.0f, static_cast<float>(frame.h)));
	const int right = static_cast<int>(CLIP(ceilf(maxX), 0.0f, static_cast<float>(frame.w)));
	const int bottom = static_cast<int>(CLIP(ceilf(maxY), 0.0f, static_cast<float>(frame.h)));
	const int lastX = source.x + source.width - 1;
	const int lastY = source.y + source.height - 1;

	for (int row = top; row < bottom; row++) {
		byte *out = static_cast<byte *>(frame.getBasePtr(left, row));
		const float y = static_cast<float>(row) + 0.5f;

		for (int column = left; column < right; column++, out += kBytesPerPixel) {
			const float x = static_cast<float>(column) + 0.5f;
			const float w = inverse[6] * x + inverse[7] * y + inverse[8];
			float u = (inverse[0] * x + inverse[1] * y + inverse[2]) / w;
			const float v = (inverse[3] * x + inverse[4] * y + inverse[5]) / w;

			if (!(u >= 0.0f && u < 1.0f && v >= 0.0f && v < 1.0f))
				continue;
			if (mirrored)
				u = 1.0f - u;

			float atX = static_cast<float>(source.x) + u * static_cast<float>(source.width);
			float atY = static_cast<float>(source.y) + v * static_cast<float>(source.height);
			Sample sampleX, sampleY;

			if (_nearestNeighbor) {
				sampleX.first = sampleX.second = MIN(lastX, static_cast<int>(atX));
				sampleY.first = sampleY.second = MIN(lastY, static_cast<int>(atY));
				sampleX.weight = sampleY.weight = 0;
			} else {
				atX = MAX(static_cast<float>(source.x), atX - 0.5f);
				atY = MAX(static_cast<float>(source.y), atY - 0.5f);
				sampleX.first = MIN(lastX, static_cast<int>(atX));
				sampleY.first = MIN(lastY, static_cast<int>(atY));
				sampleX.second = MIN(lastX, sampleX.first + 1);
				sampleY.second = MIN(lastY, sampleY.first + 1);
				sampleX.weight = static_cast<int>((atX - static_cast<float>(sampleX.first)) * 256.0f);
				sampleY.weight = static_cast<int>((atY - static_cast<float>(sampleY.first)) * 256.0f);
			}

			byte pixel[kBytesPerPixel];

			mix(pixel, pixels, sampleX, sampleY);
			if (!tint.none)
				applyTint(pixel, tint);

			blend(out, pixel);
		}
	}
}

// The picture is scaled about the centre, then turned, then moved through the matrix of the scripts.
void TSoftwareGraphics::Draw(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha, bool mirrored,
                             const unsigned int &color, int /*shader*/, float rotation, const wxPoint &rotationCenter, float scaleX,
                             float scaleY, int matrixId) {
	const auto found = _sprites.find(sprite);

	if (found == _sprites.end() || destRect.width <= 0.0f || destRect.height <= 0.0f)
		return;

	Source source;

	source.pixels = &found->_value;
	source.x = MAX(0, sourceRect.x);
	source.y = MAX(0, sourceRect.y);
	source.width = MIN(sourceRect.width, source.pixels->width - source.x);
	source.height = MIN(sourceRect.height, source.pixels->height - source.y);

	if (source.width <= 0 || source.height <= 0)
		return;

	_dirty = true;

	const Tint tint = makeTint(color, alpha);

	if (tint.factors[3] == 0)
		return;

	FloatRect dest(destRect.x + _offsetX, destRect.y + _offsetY, destRect.width, destRect.height);

	if (_batch) {
		drawUpright(source, dest, tint, mirrored);
		return;
	}

	const float centerX = rotationCenter.x < 0 ? dest.x + dest.width / 2.0f : static_cast<float>(rotationCenter.x) + _offsetX;
	const float centerY = rotationCenter.y < 0 ? dest.y + dest.height / 2.0f : static_cast<float>(rotationCenter.y) + _offsetY;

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
	float m[9] = {
		dest.width * cosine, -dest.height * sine, centerX + (dest.x - centerX) * cosine - (dest.y - centerY) * sine,
		dest.width * sine, dest.height * cosine, centerY + (dest.x - centerX) * sine + (dest.y - centerY) * cosine,
		0.0f, 0.0f, 1.0f
	};
	bool upright = (rotation == 0.0f);

	if (matricesActive && matrixId != 0 && matrix1.size() == 9) {
		// (the scripts have the columns of the matrix one after the other)
		float product[9];

		for (int row = 0; row < 3; row++) {
			for (int column = 0; column < 3; column++)
				product[row * 3 + column] = matrix1[row] * m[column] + matrix1[row + 3] * m[column + 3] + matrix1[row + 6] * m[column + 6];
		}

		memcpy(m, product, sizeof(m));
		upright = m[1] == 0.0f && m[3] == 0.0f && m[6] == 0.0f && m[7] == 0.0f && m[8] == 1.0f;
		dest = FloatRect(m[2], m[5], m[0], m[4]);
	}

	if (upright && dest.width > 0.0f && dest.height > 0.0f)
		drawUpright(source, dest, tint, mirrored);
	else
		drawTurned(source, m, tint, mirrored);
}

void TSoftwareGraphics::DrawWithLightMap(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha,
                                         bool mirrored, void * /*lightMap*/, const wxPoint & /*offset*/) {
	const unsigned int white = 0xFFFFFFFF;

	Draw(sprite, sourceRect, destRect, alpha, mirrored, white, -1, 0.0f, wxPoint{-1, -1}, 1.0f, 1.0f, 0);
}

void TSoftwareGraphics::fill(Common::Rect rect, unsigned int color, float alpha) {
	Graphics::ManagedSurface &frame = _frames[_current];
	byte pixel[kBytesPerPixel] = { 255, 255, 255, 255 };

	_dirty = true;
	rect.clip(Common::Rect(frame.w, frame.h));
	applyTint(pixel, makeTint(color, alpha));

	if (rect.isEmpty() || pixel[3] == 0)
		return;

	for (int y = rect.top; y < rect.bottom; y++) {
		byte *out = static_cast<byte *>(frame.getBasePtr(rect.left, y));

		for (int x = rect.left; x < rect.right; x++, out += kBytesPerPixel)
			blend(out, pixel);
	}
}

// The opacity is `alpha` alone: the fades of the scene changes draw their black boxes with the colour 0.
void TSoftwareGraphics::DrawBox(const wxRect &rect, unsigned int color, float alpha) {
	const Graphics::ManagedSurface &frame = _frames[_current];
	const int x = rect.x + static_cast<int>(_offsetX);
	const int y = rect.y + static_cast<int>(_offsetY);

	// (clipped here: the numbers of a Common::Rect are 16 bits)
	const int left = CLIP<int>(x, 0, frame.w);
	const int top = CLIP<int>(y, 0, frame.h);

	fill(Common::Rect(left, top, CLIP<int>(x + rect.width, left, frame.w), CLIP<int>(y + rect.height, top, frame.h)), color, alpha);
}

void TSoftwareGraphics::DrawLine(const wxPoint &from, const wxPoint &to, unsigned int color, float alpha) {
	const Graphics::ManagedSurface &frame = _frames[_current];
	int x = from.x + static_cast<int>(_offsetX);
	int y = from.y + static_cast<int>(_offsetY);
	const int x2 = to.x + static_cast<int>(_offsetX);
	const int y2 = to.y + static_cast<int>(_offsetY);
	const int dx = ABS(x2 - x);
	const int dy = -ABS(y2 - y);
	const int stepX = x < x2 ? 1 : -1;
	const int stepY = y < y2 ? 1 : -1;
	int error = dx + dy;

	for (;;) {
		if (x >= 0 && y >= 0 && x < frame.w && y < frame.h)
			fill(Common::Rect(x, y, x + 1, y + 1), color, alpha);
		if (x == x2 && y == y2)
			break;

		const int doubled = 2 * error;

		if (doubled >= dy) {
			error += dy;
			x += stepX;
		}
		if (doubled <= dx) {
			error += dx;
			y += stepY;
		}
	}

	_dirty = true;
}

// A transition shows its frames with AfterDrawScene(true, true), the frame of the game calls Swap() after it.
void TSoftwareGraphics::AfterDrawScene(bool a, bool b) {
	if (a && b)
		Swap();
}

void TSoftwareGraphics::Swap() {
	_offsetX = 0.0f;
	_offsetY = 0.0f;
	SetFadeDrawn(false);

	if (!_dirty)
		return;

	_dirty = false;
	g_engine->showFrame(_frames[_current]);
	_current ^= 1;
	_frames[_current].clear(_frames[_current].format.RGBToColor(0, 0, 0));
}

bool TSoftwareGraphics::ReadScreen(Std::vector<unsigned char> &rgb, int &width, int &height) {
	const Graphics::ManagedSurface &frame = GetFrame();

	width = frame.w;
	height = frame.h;
	rgb.resize(static_cast<size_t>(width) * height * 3);

	byte *out = rgb.data();

	for (int y = 0; y < height; y++) {
		const byte *in = static_cast<const byte *>(frame.getBasePtr(0, y));

		for (int x = 0; x < width; x++, in += kBytesPerPixel, out += 3) {
			out[0] = in[0];
			out[1] = in[1];
			out[2] = in[2];
		}
	}

	return true;
}

} // End of namespace Visionnaire
