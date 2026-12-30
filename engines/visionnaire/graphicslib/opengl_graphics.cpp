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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/opengl/context.h"
#include "graphics/opengl/shader.h"
#include "math/vector4d.h"
#include "visionnaire/graphicslib/opengl_graphics.h"
#include "visionnaire/graphicslib/opengl_shader.h"

namespace Visionnaire {

static const char *const kVertexShader =
	"attribute vec3 position;\n"
	"attribute vec2 texCoord;\n"
	"varying vec2 uv;\n"
	"void main() {\n"
	"	uv = texCoord;\n"
	"	gl_Position = vec4(position.xy, 0.0, position.z);\n"
	"}\n";

static const char *const kFragmentShader =
	"#ifdef GL_ES\n"
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
	"precision highp float;\n"
	"#else\n"
	"precision mediump float;\n"
	"#endif\n"
	"#endif\n"
	"uniform sampler2D picture;\n"
	"uniform vec4 tint;\n"
	"uniform vec4 bounds;\n"
	"varying vec2 uv;\n"
	"void main() {\n"
	"	gl_FragColor = texture2D(picture, clamp(uv, bounds.xy, bounds.zw)) * tint;\n"
	"}\n";

static const float kNoTint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static const float kNoBounds[4] = { 0.0f, 0.0f, 1.0f, 1.0f };

// The top byte of the colour is not used: the data has colours like 00ABAFB1 for the text.
static void makeTint(float (&tint)[4], unsigned int color, float alpha) {
	const float opacity = CLIP(alpha, 0.0f, 1.0f);

	for (int i = 0; i < 3; i++)
		tint[i] = static_cast<float>((color >> (i * 8)) & 0xFF) / 255.0f * opacity;

	tint[3] = opacity;
}

TOpenGLGraphics::TOpenGLGraphics(int width, int height, bool nearestNeighbor) : _nearestNeighbor(nearestNeighbor) {
	static const char *const attributes[] = { "position", "texCoord", nullptr };

	SetSize(width, height);
	SetSurfaceSize(width, height);

	_shader = OpenGL::Shader::fromStrings("visionnaire", kVertexShader, kFragmentShader, attributes);
	_vertices = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, 4 * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);
	_shader->enableVertexAttribute("position", _vertices, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
	_shader->enableVertexAttribute("texCoord", _vertices, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 3 * sizeof(float));

	// (a pixel is left around each part of a sprite)
	_maxTileSize = MAX(OpenGLContext.maxTextureSize, 64) - 2;

	const byte white[4] = { 255, 255, 255, 255 };

	_white = createTexture(1, 1, white);

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_screenFramebuffer);
	for (Target &frame : _frames)
		createTarget(frame);
}

// The pictures are smoothed when a shader reads between their pixels. Starts black.
void TOpenGLGraphics::createTarget(Target &target) {
	target.texture = createTexture(GetWidth(), GetHeight(), nullptr);
	glBindTexture(GL_TEXTURE_2D, target.texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glBindTexture(GL_TEXTURE_2D, 0);

	GLint previous = 0;

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);
	glGenFramebuffers(1, &target.framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.texture, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		warning("Could not make a framebuffer of %d x %d", GetWidth(), GetHeight());

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glBindFramebuffer(GL_FRAMEBUFFER, previous);
}

// The blend factors of the engine's numbers 1 to 11
static GLenum blendFactor(int mode) {
	static const GLenum kFactors[] = {
		GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
		GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA_SATURATE
	};

	return (mode >= 1 && mode <= ARRAYSIZE(kFactors)) ? kFactors[mode - 1] : GL_ZERO;
}

// Each pass draws the buffer `source` over the buffer `target`: 0 is the frame as source and the result as target.
void TOpenGLGraphics::runPasses() {
	if (!g_subSys || shader_renderpasses->empty() || (*shader_renderpasses)[0].empty())
		return;

	TOpenGLSubSys &subSys = *static_cast<TOpenGLSubSys *>(g_subSys);
	const Std::vector<TRenderPass> &passes = (*shader_renderpasses)[0];

	if (!_output.texture)
		createTarget(_output);

	GLint screen = 0;

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &screen);
	glBindFramebuffer(GL_FRAMEBUFFER, _output.framebuffer);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_SCISSOR_TEST);

	for (uint number = 0; number < passes.size(); number++) {
		const TRenderPass &pass = passes[number];
		const uint source = MAX(0, pass.source);
		const uint target = MAX(0, pass.target);

		// (a number from a script)
		if (source > 16 || target > 16)
			continue;

		while (_buffers.size() < MAX(source, target)) {
			Target buffer;

			createTarget(buffer);
			_buffers.push_back(buffer);
		}

		TOpenGLShader *shader = nullptr;
		int index = 1;

		for (TShader *candidate : *shader_list) {
			if (index++ == pass.shader)
				shader = static_cast<TOpenGLShader *>(candidate);
		}

		if (!shader || !shader->IsReady())
			shader = &subSys.GetCopyShader();

		const Target &from = source ? _buffers[source - 1] : _frames[_current];
		const float scale = source ? from.scale : 1.0f;
		float downsize = 1.0f;

		if (target) {
			Target &into = _buffers[target - 1];

			downsize = MAX(1.0f, pass.downsize);
			into.scale = 1.0f / downsize;
			glBindFramebuffer(GL_FRAMEBUFFER, into.framebuffer);
		} else {
			glBindFramebuffer(GL_FRAMEBUFFER, _output.framebuffer);
		}

		glViewport(0, 0, static_cast<int>(GetWidth() / downsize), static_cast<int>(GetHeight() / downsize));

		if (pass.clear) {
			glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
			glClear(GL_COLOR_BUFFER_BIT);
		}

		glEnable(GL_BLEND);
		glBlendFunc(blendFactor(pass.compSrc), blendFactor(pass.compDst));
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, from.texture);
		subSys.SetQuadScale(scale);
		shader->DrawPass(number);
	}

	glBindTexture(GL_TEXTURE_2D, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, screen);

	// the result is the frame now
	SWAP(_frames[_current], _output);
}

TOpenGLGraphics::~TOpenGLGraphics() {
	ClearCache();

	// (the handles that the cache did not hold)
	for (auto &sprite : _sprites) {
		for (const Tile &tile : sprite._value.tiles)
			glDeleteTextures(1, &tile.texture);
	}

	_buffers.push_back(_frames[0]);
	_buffers.push_back(_frames[1]);
	_buffers.push_back(_output);

	for (const Target &target : _buffers) {
		glDeleteFramebuffers(1, &target.framebuffer);
		glDeleteTextures(1, &target.texture);
	}
	glDeleteTextures(1, &_white);
	OpenGL::Shader::freeBuffer(_vertices);
	delete _shader;
}

// ScummVM scales the picture of the game to the window
void TOpenGLGraphics::CalculateDisplayedArea(const wxSize &/*windowSize*/, const wxSize &pictureSize, wxRect *displayedArea) {
	*displayedArea = wxRect(0, 0, pictureSize.width, pictureSize.height);
}

GLuint TOpenGLGraphics::createTexture(int width, int height, const void *rgba) {
	GLuint texture = 0;

	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	glBindTexture(GL_TEXTURE_2D, 0);
	return texture;
}

// The colours of the data are already multiplied by the alpha
bool TOpenGLGraphics::CreateSprite(TSpriteHandle **sprite, const char *data, int width, int height, int bytesPerPixel, int pitch,
                                   bool flag) {
	if (!TGraphicsInterface::CreateSprite(sprite, data, width, height, bytesPerPixel, pitch, flag))
		return false;

	Sprite &made = _sprites[*sprite];
	Std::vector<byte> rgba;

	made.width = width;
	made.height = height;

	for (int top = 0; top < height; top += _maxTileSize) {
		for (int left = 0; left < width; left += _maxTileSize) {
			Tile tile;

			// (not through the constructor of the rectangle: it checks its numbers)
			tile.covered.left = left;
			tile.covered.top = top;
			tile.covered.right = MIN(width, left + _maxTileSize);
			tile.covered.bottom = MIN(height, top + _maxTileSize);
			tile.held = tile.covered;
			tile.held.grow(1);
			tile.held.clip(Common::Rect(width, height));
			rgba.clear();
			rgba.resize(static_cast<size_t>(tile.held.width()) * tile.held.height() * 4);

			if (data && bytesPerPixel >= 3) {
				byte *out = rgba.data();

				for (int y = tile.held.top; y < tile.held.bottom; y++) {
					const byte *in = reinterpret_cast<const byte *>(data) + static_cast<size_t>(y) * pitch +
						static_cast<size_t>(tile.held.left) * bytesPerPixel;

					for (int x = tile.held.left; x < tile.held.right; x++, in += bytesPerPixel, out += 4) {
						out[0] = in[0];
						out[1] = in[1];
						out[2] = in[2];
						out[3] = (bytesPerPixel > 3) ? in[3] : 255;
					}
				}
			}

			tile.texture = createTexture(tile.held.width(), tile.held.height(), rgba.data());
			made.tiles.push_back(tile);
		}
	}

	return true;
}

void TOpenGLGraphics::OnSpriteHandleReleased(TSpriteHandle *handle) {
	const auto found = _sprites.find(handle);

	if (found != _sprites.end()) {
		for (const Tile &tile : found->_value.tiles)
			glDeleteTextures(1, &tile.texture);

		_sprites.erase(handle);
	}

	TGraphicsInterface::OnSpriteHandleReleased(handle);
}

void TOpenGLGraphics::SetOffset(float x, float y) {
	_offsetX = x;
	_offsetY = y;
}

void TOpenGLGraphics::BeginBatch() {
	_batch = true;
}

void TOpenGLGraphics::EndBatch() {
	_batch = false;
}

TOpenGLGraphics::Vertex TOpenGLGraphics::vertex(float x, float y, float w, float u, float v, int width, int height) {
	const Vertex result = { 2.0f * x / width - w, 2.0f * y / height - w, w, u, v };

	return result;
}

void TOpenGLGraphics::beginFrame(int frame) {
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_screenFramebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, _frames[frame].framebuffer);
	glViewport(0, 0, GetWidth(), GetHeight());
}

void TOpenGLGraphics::endFrame() {
	glBindFramebuffer(GL_FRAMEBUFFER, _screenFramebuffer);
}

void TOpenGLGraphics::drawQuad(GLuint texture, const Vertex (&corners)[4], const float (&tint)[4], const float (&bounds)[4],
                               bool blend) {
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_SCISSOR_TEST);

	if (blend) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	} else {
		glDisable(GL_BLEND);
	}

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture);
	glBindBuffer(GL_ARRAY_BUFFER, _vertices);
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(corners), corners);

	// (ScummVM draws with programs of its own in between)
	_shader->use(true);
	_shader->setUniform("picture", 0);
	_shader->setUniform("tint", Math::Vector4d(tint[0], tint[1], tint[2], tint[3]));
	_shader->setUniform("bounds", Math::Vector4d(bounds[0], bounds[1], bounds[2], bounds[3]));
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	_shader->unbind();
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

// The picture is scaled about the centre, then turned, then moved through the matrix of the scripts.
void TOpenGLGraphics::Draw(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha, bool mirrored,
                           const unsigned int &color, int /*shader*/, float rotation, const wxPoint &rotationCenter, float scaleX,
                           float scaleY, int matrixId) {
	const auto found = _sprites.find(sprite);

	if (found == _sprites.end() || destRect.width <= 0.0f || destRect.height <= 0.0f)
		return;

	Sprite &picture = found->_value;
	const int sourceX = MAX(0, sourceRect.x);
	const int sourceY = MAX(0, sourceRect.y);
	const int sourceWidth = MIN(sourceRect.width, picture.width - sourceX);
	const int sourceHeight = MIN(sourceRect.height, picture.height - sourceY);

	if (sourceWidth <= 0 || sourceHeight <= 0)
		return;

	_dirty = true;

	float tint[4];

	makeTint(tint, color, alpha);
	if (tint[3] <= 0.0f)
		return;

	FloatRect dest(destRect.x + _offsetX, destRect.y + _offsetY, destRect.width, destRect.height);
	float m[9] = { dest.width, 0.0f, dest.x, 0.0f, dest.height, dest.y, 0.0f, 0.0f, 1.0f };
	bool upright = true;

	if (!_batch)
		upright = GetTransform(dest, _offsetX, _offsetY, rotation, rotationCenter, scaleX, scaleY, matrixId, m);

	const bool sameSize = upright && fabsf(dest.width - static_cast<float>(sourceWidth)) <= 0.5f &&
		fabsf(dest.height - static_cast<float>(sourceHeight)) <= 0.5f;
	const bool smooth = !sameSize && !_nearestNeighbor;

	beginFrame(_current);

	for (Tile &tile : picture.tiles) {
		const int left = MAX<int>(sourceX, tile.covered.left);
		const int top = MAX<int>(sourceY, tile.covered.top);
		const int right = MIN<int>(sourceX + sourceWidth, tile.covered.right);
		const int bottom = MIN<int>(sourceY + sourceHeight, tile.covered.bottom);

		if (left >= right || top >= bottom)
			continue;

		if (tile.smooth != smooth) {
			tile.smooth = smooth;
			glBindTexture(GL_TEXTURE_2D, tile.texture);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
		}

		const float heldWidth = tile.held.width();
		const float heldHeight = tile.held.height();
		Vertex corners[4];

		for (int i = 0; i < 4; i++) {
			const int pixelX = (i & 1) ? right : left;
			const int pixelY = (i >> 1) ? bottom : top;
			float s = static_cast<float>(pixelX - sourceX) / sourceWidth;
			const float t = static_cast<float>(pixelY - sourceY) / sourceHeight;

			if (mirrored)
				s = 1.0f - s;

			corners[i] = vertex(m[0] * s + m[1] * t + m[2], m[3] * s + m[4] * t + m[5], m[6] * s + m[7] * t + m[8],
			                    (pixelX - tile.held.left) / heldWidth, (pixelY - tile.held.top) / heldHeight,
			                    GetWidth(), GetHeight());
		}

		// the smoothing takes no pixels from outside the part that is drawn
		const float bounds[4] = {
			(MAX<int>(sourceX, tile.held.left) + 0.5f - tile.held.left) / heldWidth,
			(MAX<int>(sourceY, tile.held.top) + 0.5f - tile.held.top) / heldHeight,
			(MIN<int>(sourceX + sourceWidth, tile.held.right) - 0.5f - tile.held.left) / heldWidth,
			(MIN<int>(sourceY + sourceHeight, tile.held.bottom) - 0.5f - tile.held.top) / heldHeight
		};

		drawQuad(tile.texture, corners, tint, bounds, true);
	}

	endFrame();
}

void TOpenGLGraphics::DrawWithLightMap(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha,
                                       bool mirrored, void * /*lightMap*/, const wxPoint & /*offset*/) {
	const unsigned int white = 0xFFFFFFFF;

	Draw(sprite, sourceRect, destRect, alpha, mirrored, white, -1, 0.0f, wxPoint{-1, -1}, 1.0f, 1.0f, 0);
}

// The opacity is `alpha` alone: the fades of the scene changes draw their black boxes with the colour 0.
void TOpenGLGraphics::DrawBox(const wxRect &rect, unsigned int color, float alpha) {
	const float x = rect.x + static_cast<int>(_offsetX);
	const float y = rect.y + static_cast<int>(_offsetY);
	float tint[4];

	_dirty = true;
	makeTint(tint, color, alpha);

	if (rect.width <= 0 || rect.height <= 0 || tint[3] <= 0.0f)
		return;

	Vertex corners[4];

	for (int i = 0; i < 4; i++)
		corners[i] = vertex((i & 1) ? x + rect.width : x, (i >> 1) ? y + rect.height : y, 1.0f, 0.5f, 0.5f, GetWidth(), GetHeight());

	beginFrame(_current);
	drawQuad(_white, corners, tint, kNoBounds, true);
	endFrame();
}

// A pixel wide, as the software renderer draws it
void TOpenGLGraphics::DrawLine(const wxPoint &from, const wxPoint &to, unsigned int color, float alpha) {
	const float x1 = from.x + static_cast<int>(_offsetX) + 0.5f;
	const float y1 = from.y + static_cast<int>(_offsetY) + 0.5f;
	const float x2 = to.x + static_cast<int>(_offsetX) + 0.5f;
	const float y2 = to.y + static_cast<int>(_offsetY) + 0.5f;
	const bool flat = ABS(to.x - from.x) >= ABS(to.y - from.y);
	const float acrossX = flat ? 0.0f : 0.5f;
	const float acrossY = flat ? 0.5f : 0.0f;
	const float alongX = flat ? (x2 >= x1 ? 0.5f : -0.5f) : 0.0f;
	const float alongY = flat ? 0.0f : (y2 >= y1 ? 0.5f : -0.5f);
	float tint[4];

	_dirty = true;
	makeTint(tint, color, alpha);

	const Vertex corners[4] = {
		vertex(x1 - alongX - acrossX, y1 - alongY - acrossY, 1.0f, 0.5f, 0.5f, GetWidth(), GetHeight()),
		vertex(x2 + alongX - acrossX, y2 + alongY - acrossY, 1.0f, 0.5f, 0.5f, GetWidth(), GetHeight()),
		vertex(x1 - alongX + acrossX, y1 - alongY + acrossY, 1.0f, 0.5f, 0.5f, GetWidth(), GetHeight()),
		vertex(x2 + alongX + acrossX, y2 + alongY + acrossY, 1.0f, 0.5f, 0.5f, GetWidth(), GetHeight())
	};

	beginFrame(_current);
	drawQuad(_white, corners, tint, kNoBounds, true);
	endFrame();
}

// `flip`: the first line of the texture is at the top of the picture, the one of the screen at the bottom.
void TOpenGLGraphics::present(GLuint texture, const Common::Rect &area, bool flip) {
	const int width = g_system->getWidth();
	const int height = g_system->getHeight();
	Vertex corners[4];

	for (int i = 0; i < 4; i++) {
		const float x = (i & 1) ? area.right : area.left;
		const float y = (i >> 1) ? area.bottom : area.top;

		corners[i] = vertex(x, flip ? height - y : y, 1.0f, (i & 1) ? 1.0f : 0.0f, (i >> 1) ? 1.0f : 0.0f, width, height);
	}

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_screenFramebuffer);
	glViewport(0, 0, width, height);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	drawQuad(texture, corners, kNoTint, kNoBounds, false);
	g_system->updateScreen();
}

// `b` says that what was drawn so far is for the shaders. A transition shows its frames with
// AfterDrawScene(true, true), the frame of the game calls Swap() after it.
void TOpenGLGraphics::AfterDrawScene(bool a, bool b) {
	if (b && _dirty && !_passesRun) {
		runPasses();
		_passesRun = true;
	}

	if (a && b)
		Swap();
}

void TOpenGLGraphics::Swap() {
	_offsetX = 0.0f;
	_offsetY = 0.0f;
	SetFadeDrawn(false);
	_passesRun = false;

	if (!_dirty)
		return;

	_dirty = false;
	present(_frames[_current].texture, Common::Rect(g_system->getWidth(), g_system->getHeight()), true);
	_current ^= 1;

	beginFrame(_current);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	endFrame();
}

bool TOpenGLGraphics::ReadScreen(Std::vector<unsigned char> &rgb, int &width, int &height) {
	width = GetWidth();
	height = GetHeight();

	Std::vector<byte> rgba;

	rgba.resize(static_cast<size_t>(width) * height * 4);
	rgb.resize(static_cast<size_t>(width) * height * 3);

	beginFrame(_current ^ 1);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	endFrame();

	for (size_t i = 0; i < static_cast<size_t>(width) * height; i++)
		memcpy(&rgb[i * 3], &rgba[i * 4], 3);

	return true;
}

// In the middle of the screen, made smaller when it does not fit
void TOpenGLGraphics::ShowSurface(const Graphics::ManagedSurface &surface) {
	const int screenWidth = g_system->getWidth();
	const int screenHeight = g_system->getHeight();
	const float scale = MIN(1.0f, MIN(static_cast<float>(screenWidth) / surface.w, static_cast<float>(screenHeight) / surface.h));
	const int width = static_cast<int>(surface.w * scale);
	const int height = static_cast<int>(surface.h * scale);
	const int left = (screenWidth - width) / 2;
	const int top = (screenHeight - height) / 2;

	Graphics::Surface *rgba = surface.rawSurface().convertTo(Graphics::PixelFormat::createFormatRGBA32());
	const int textureWidth = MIN<int>(rgba->w, _maxTileSize);
	const int textureHeight = MIN<int>(rgba->h, _maxTileSize);
	const GLuint texture = createTexture(textureWidth, textureHeight, nullptr);

	glBindTexture(GL_TEXTURE_2D, texture);
	for (int y = 0; y < textureHeight; y++)
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, y, textureWidth, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba->getBasePtr(0, y));
	glBindTexture(GL_TEXTURE_2D, 0);

	present(texture, Common::Rect(left, top, left + width, top + height), true);

	glDeleteTextures(1, &texture);
	rgba->free();
	delete rgba;
}

} // End of namespace Visionnaire
