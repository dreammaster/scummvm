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

#ifndef VISIONNAIRE_GRAPHICSLIB_GRAPHICS_H
#define VISIONNAIRE_GRAPHICSLIB_GRAPHICS_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/graphicslib/sprite_cache.h"
#include "visionnaire/graphicslib/vector3d.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Graphics {
class ManagedSurface;
}

namespace Visionnaire {

class TPictureIO;
class TPreloadedPicManager;
class TSignalSlot;
struct TPictureMemBlock;
class TPictureMEM;
class TParticleSystem;

enum class TInterpolationEnum : int {};

class TGraphicsInterface {
public:
	TGraphicsInterface();
	virtual ~TGraphicsInterface();

	TPreloadedPicManager *GetPreloadedPicManager();
	/** The sprite cache. */
	TSpriteCache *GetSpriteCache() {
		return &_spriteCache;
	}
	TSpriteHandle *GetSpriteFromCache(const wxString &name);
	void AddToCache(const wxString &name, TSpriteHandle *sprite);
	void PrintCacheContents(Std::list<wxString> &lines);
	void ClearCache();
	TPictureMemBlock *GetLightMapMemBlock();
	bool RemoveFromCache(const wxString &name);
	TPictureMemBlock *GetMainMemBlock();
	/** The picture of the game as it was last shown; null when none was made. */
	virtual TPictureMEM *GetSnapshotForSavegame();
	// The snapshot that the next savegames show is made by MakeSnapshotForSavegame and let go by
	// ClearSnapshotForSavegame.
	virtual bool CaptureScreen(TPictureIO &picture);
	/** Takes the picture of the game as it was last shown, unless a kept one is there and `keep` is false; `keep` keeps it. */
	virtual void MakeSnapshotForSavegame(bool keep);
	/** Lets the snapshot go, unless it is kept and `keep` is false; `keep` also lets go of the keeping. */
	virtual void ClearSnapshotForSavegame(bool keep);
	/**
	 * What a backend gives to the snapshots: the picture of the game that was shown last, as 3 bytes (red,
	 * green, blue) to a pixel, the lines from the top.
	 */
	virtual bool ReadScreen(Std::vector<unsigned char> &rgb, int &width, int &height);
	virtual void CalculateDisplayedArea(const wxSize &windowSize, const wxSize &renderSize, wxRect *displayedArea);
	/** False when it cannot. Here only the area is worked out. */
	virtual bool InitGraphics(const wxSize &windowSize, wxSize &renderSize, wxRect *displayedArea);
	virtual void ToggleWindowMode();
	virtual bool SetWindowSize(int width, int height);
	virtual bool IsFullscreen();

	void SetFilters(TInterpolationEnum a, TInterpolationEnum b);
	void PreallocateTextures(int count);
	void SetCacheSize(int size);

	int GetCacheSpriteCount() const;
	bool UpdateCache();

	virtual void OnSpriteHandleReleased(TSpriteHandle *handle);
	virtual void FinishDraw();
	/** Makes the sprite (the backend's texture) of `width` x `height` pixels of `bytesPerPixel` bytes from `data` and puts the
	 *  handle in `sprite`; false if it cannot be made. Here only the handle is made, with the memory the pixels take. */
	virtual bool CreateSprite(TSpriteHandle **sprite, const char *data, int width, int height, int bytesPerPixel, int pitch,
	                          bool flag);

	// The calls of TMasterControl::Draw/Signal/PlayAVI that bracket the drawing of a frame.
	virtual void BeforeDrawScene(bool a, int b);
	virtual void AfterDrawScene(bool a, bool b);
	virtual void Swap();
	virtual void SetDirectToScreen();

	/** The transition between two scenes, played to its end before it returns. */
	virtual void FadeIn(int effect, int time, TSpriteHandle *first, TSpriteHandle *second, TSignalSlot *sound, TSignalSlot *game);
	/**
	 * The effect the transition draws now, how far it is (0 to 1), and whether the backend drew something for
	 * it.
	 */
	int GetFadeEffect() const {
		return _fadeEffect;
	}
	float GetFadeProgress() const {
		return _fadeProgress;
	}
	void SetFadeDrawn(bool drawn) {
		_fadeDrawn = drawn;
	}
	/** The size of the surface: the whole screen, as the transitions cover it. */
	int GetSurfaceWidth() const {
		return _surfaceWidth;
	}
	int GetSurfaceHeight() const {
		return _surfaceHeight;
	}
	void SetSurfaceSize(int width, int height) {
		_surfaceWidth = width;
		_surfaceHeight = height;
	}
	virtual void BeginBatch();
	virtual void EndBatch();

	/** The size of the picture that the game is drawn on. */
	int GetWidth() const {
		return _width;
	}
	int GetHeight() const {
		return _height;
	}
	void SetSize(int width, int height) {
		_width = width;
		_height = height;
	}

	/**
	 * While a batch is open (BeginBatch()) the quads are collected and rotation, scale and matrix are not used.
	 * The backend's.
	 */
	virtual void Draw(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha, bool mirrored,
	                  const unsigned int &color, int shader, float rotation, const wxPoint &rotationCenter, float scaleX,
	                  float scaleY, int matrixId);
	/** The backend's. */
	virtual void DrawBox(const wxRect &rect, unsigned int color, float alpha);
	/** The backend's. */
	virtual void DrawLine(const wxPoint &from, const wxPoint &to, unsigned int color, float alpha);
	virtual void DrawWithLightMap(TSpriteHandle *sprite, const wxRect &sourceRect, const FloatRect &destRect, float alpha,
	                              bool mirrored, void *lightMap, const wxPoint &offset);

	/** The objects and the scene with particles move by the negated scroll position. The backend's. */
	virtual void SetOffset(float x, float y);
	/** The backend's. */
	virtual void Draw(TParticleSystem &system, bool first, bool second);
	/** The matrix of the drawing: an object drawn through a matrix multiplies it by its own. */
	TMatrix4 &GetMatrix() {
		return _matrix;
	}
	/** Used before the particles are drawn. */
	void MultiplyByMatrix1();

	/**
	 * Narrows the rectangle to the part that is not transparent. NOTE: the original skips the bottom lines when
	 * exactly one column was taken off at the left; this is kept.
	 */
	void RemoveTransparentEdges(int &left, int &top, int &width, int &height, int pitch, int originY, int originX,
	                            const char *rgba);
	void RemoveTransparentEdges(int &left, int &top, int &width, int &height, const char *rgba);
	/** The memory a sprite handle takes (the handle's own number). */
	int GetSpriteMemSize(TSpriteHandle *handle) const;

	/** Shows a picture of its own in place of the game's (the debugger's pictures). */
	virtual void ShowSurface(const Graphics::ManagedSurface &surface);

protected:
	/**
	 * Places a picture: scaled about the centre, turned, then moved through the matrix of the scripts. `dest` and
	 * `offset` are of the screen, `m` moves the corners of the square from 0, 0 to 1, 1 to those of the picture.
	 * True when it stays upright: `dest` is then its rectangle.
	 */
	static bool GetTransform(FloatRect &dest, float offsetX, float offsetY, float rotation, const wxPoint &rotationCenter,
	                         float scaleX, float scaleY, int matrixId, float (&m)[9]);

private:
	int _width = 0;
	int _height = 0;
	int _surfaceWidth = 0;
	int _surfaceHeight = 0;
	int _fadeEffect = 0;
	int _fadeAux = 0;
	float _fadeProgress = 0.0f;
	bool _fadeDrawn = false;
	TSpriteCache _spriteCache;
	TPreloadedPicManager *_preloadedPicManager = nullptr;
	TPictureMEM *_snapshot = nullptr;
	bool _snapshotMade = false;
	bool _snapshotKept = false;
	TMatrix4 _matrix;
};

extern TGraphicsInterface *graphics;

extern int defaultShader;
void ShaderCallback(int shader, TVisObjRef *ref);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_GRAPHICS_H
