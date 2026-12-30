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

#ifndef VISIONNAIRE_GRAPHICSLIB_OPENGL_GRAPHICS_H
#define VISIONNAIRE_GRAPHICSLIB_OPENGL_GRAPHICS_H

#include "common/hash-ptr.h"
#include "common/hashmap.h"
#include "common/std/vector.h"
#include "graphics/managed_surface.h"
#include "graphics/opengl/system_headers.h"
#include "visionnaire/graphicslib/graphics.h"

namespace OpenGL {
class Shader;
}

namespace Visionnaire {

/** Draws with OpenGL into a texture of the size of the game, which is then drawn on the screen. */
class TOpenGLGraphics : public TGraphicsInterface {
public:
	/** `nearestNeighbor`: pictures that are drawn in another size are not smoothed. */
	TOpenGLGraphics(int width, int height, bool nearestNeighbor = false);
	~TOpenGLGraphics() override;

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
	void ShowSurface(const Graphics::ManagedSurface &surface) override;

private:
	/** A part of a sprite: its pictures can be larger than the textures of the card. */
	struct Tile {
		GLuint texture = 0;
		Common::Rect covered;   // the pixels of the sprite it draws
		Common::Rect held;      // the pixels in the texture: one more on each side, for the smoothing
		bool smooth = false;
	};
	struct Sprite {
		int width = 0;
		int height = 0;
		Std::vector<Tile> tiles;
	};
	struct Vertex {
		float x, y, w;
		float u, v;
	};

	/** A texture with a framebuffer to draw into it, of the size of the game. */
	struct Target {
		GLuint texture = 0;
		GLuint framebuffer = 0;
		float scale = 1.0f;   // the part that was drawn, when a pass draws smaller
	};

	static GLuint createTexture(int width, int height, const void *rgba);
	void createTarget(Target &target);
	/** The passes that shaderSetOptions() set up, over the frame as it is. */
	void runPasses();
	/** Draws four corners (top left, top right, bottom left, bottom right) into the framebuffer that is bound. */
	void drawQuad(GLuint texture, const Vertex (&corners)[4], const float (&tint)[4], const float (&bounds)[4], bool blend);
	/** `position` of a picture of `width` x `height` pixels, its first line at the start of the texture that is drawn into. */
	static Vertex vertex(float x, float y, float w, float u, float v, int width, int height);
	/** Binds the frame that is drawn; endFrame() puts the framebuffer of the screen back. */
	void beginFrame(int frame);
	void endFrame();
	/** Draws a texture over the whole screen, or over `area` of it, and shows it. */
	void present(GLuint texture, const Common::Rect &area, bool flip);

	OpenGL::Shader *_shader;
	GLuint _vertices = 0;
	GLuint _white = 0;
	Target _frames[2];         // the frame that is drawn, and the last one that was shown
	Target _output;            // of the passes
	Std::vector<Target> _buffers;   // of the passes, from number 1
	bool _passesRun = false;
	GLint _screenFramebuffer = 0;
	int _current = 0;
	int _maxTileSize = 0;
	Common::HashMap<TSpriteHandle *, Sprite> _sprites;
	float _offsetX = 0.0f;
	float _offsetY = 0.0f;
	bool _nearestNeighbor;
	bool _batch = false;
	bool _dirty = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_OPENGL_GRAPHICS_H
