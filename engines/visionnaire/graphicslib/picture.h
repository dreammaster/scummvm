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

#ifndef VISIONNAIRE_GRAPHICSLIB_PICTURE_H
#define VISIONNAIRE_GRAPHICSLIB_PICTURE_H

#include "common/std/vector.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/graphicslib/t_picture_format.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/graphicslib/t_picture_preloader.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TFramebuffer;
class TPaintControl;

class TPictureIO : public TPictureMEM {
public:
	enum class ePreloadingStatus { NotPreloading, Preloading, Preloaded };
	/** LoadPicture(): Normal looks in the sprite cache first, ForceReload reads the file again; MemoryOnly (the original passes 2)
	 *  reads the pixels and makes no sprite. */
	enum class eLoadSetting { Normal, ForceReload, MemoryOnly };

	TPictureIO();
	TPictureIO(const TSprite &sprite, bool ownsSprite);
	virtual ~TPictureIO();

	TPictureIO(const TPictureIO &) = delete;
	TPictureIO &operator=(const TPictureIO &other);

	// The paint control pictures currently draw relative to.
	static TPaintControl *s_pPaintControl;

	static void RetryFailedPicturesLoad();
	static void TestCacheFileTime(bool enable);

	void Set(const TSprite &sprite);
	void Clear();
	void RemoveSprite();

	wxString GetSpriteName() const;
	void SetParallax(int x, int y);
	bool LoadSpriteFromCache();

	bool GetFormat(TFile &file, TPictureFormat **outFormat, const wxString &formatHint) const;
	bool LoadHeader(TFile &file, TPictureFormat **outFormat);
	bool ReadPictureFile();
	/** Reads the size of the picture from its file if it is not known yet (a picture that has none is marked as failed). */
	bool EnsureSizeValid();
	bool LoadRect(TSprite &sprite);

	bool CreateFromFramebuffer(TFramebuffer *framebuffer);
	bool CreateSprite(bool preload);
	/** The picture is these pixels (the picture takes them over). */
	bool CreateSprite(void *pixels, int width, int height, int bpp);
	bool CreateEmptySprite(int width, int height, int bpp, bool preload);
	bool CreateSpriteTexture(const wxFileName &file);

	bool FinishPreloaderRead(int result);
	void CleanupPreloader();
	/** Opens the file and reads the header on the thread of the game, the data is read by FinishPreloaderRead(): the size
	 *  (height << 32 | width), or -1 if the file cannot be read. */
	unsigned long long PreparePreloaderLoad(wxFileName file);
	bool LoadPicture(wxFileName file, eLoadSetting loadSetting);
	bool RefreshSprite(bool force);

	bool IsTransparent(const wxPoint &point) const;
	/** Writes the picture as a PNG (`webp`: as a WebP). */
	bool SavePicture(const wxFileName &file, bool webp) const;
	bool WritePicture(TPictureFormat &format, const wxFileName &file) const;

	wxRect GetDestRect() const;
	/** Works out where the picture is drawn. */
	void PreparePaint(wxRect &sourceRect, FloatRect &destRect);
	unsigned long GetSpriteMemSize() const;
	TSpriteHandle *GetSpriteHandle() const;

	void SetPreloadingStatus(ePreloadingStatus status);
	ePreloadingStatus GetPreloadingStatus();
	void SetPreloader(TPicturePreloader *preloader);
	TPicturePreloader *GetPreloader();

	void DrawWithDestRect(const wxRect &destRect, float alpha, unsigned int color);
	void DrawWithSrcRect(const wxRect &srcRect, float alpha, unsigned int color);
	void DrawWithLightMap(float alpha, unsigned int color, void *lightMap);
	void Draw(float alpha, unsigned int color);
	void SetShader(int shader) {
		_shader = shader;
	}
	// Written with the order a picture is to be preloaded in before it is handed to the preloader.
	void SetPreloadPriority(int priority) {
		_preloadPriority = priority;
	}
	// Written from the rotation, rotation centre, scale and matrix id fields of the object an animation is drawn
	// for, just before Draw().
	void SetRotation(float rotation) {
		_rotation = rotation;
	}
	void SetRotationCenter(const wxPoint &center) {
		_rotationCenter = center;
	}
	void SetScale(float scaleX, float scaleY) {
		_scaleX = scaleX;
		_scaleY = scaleY;
	}
	void SetScaleX(float scaleX) {
		_scaleX = scaleX;
	}
	void SetScaleY(float scaleY) {
		_scaleY = scaleY;
	}
	float GetRotation() const {
		return _rotation;
	}
	const wxPoint &GetRotationCenter() const {
		return _rotationCenter;
	}
	int GetShader() const {
		return _shader;
	}
	float GetScaleX() const {
		return _scaleX;
	}
	float GetScaleY() const {
		return _scaleY;
	}
	void SetMatrixId(int matrixId) {
		_matrixId = matrixId;
	}
	int GetMatrixId() const {
		return _matrixId;
	}

private:
	// Common "release current sprite handle, tell the graphics backend,
	// reset the transient flags" sequence shared (near-verbatim in the
	// original) by the destructor, both constructors, Set(), and Clear().
	void ReleaseSpriteHandle();
	/** Notes the picture for RetryFailedPicturesLoad() (once). */
	void noteFailedLoad();

	static Std::vector<TPictureIO *> *_loadFailedPics;
	static wxCriticalSection RetryFailedPicturesSection;
	static wxCriticalSection _mutexStatus;
	static bool s_bTestCacheFileTime;

	TSpriteHandle *_spriteHandle = nullptr;
	bool _flag90 = false;
	wxRect _destRect;
	bool _ownsSprite = false;
	int _parallaxX = 0;
	int _parallaxY = 0;
	TFile *_preloadFile = nullptr;
	TPictureFormat *_preloadFormat = nullptr;
	int _preloadPriority = -1;
	ePreloadingStatus _preloadingStatus = ePreloadingStatus::NotPreloading;
	TPicturePreloader *_preloader = nullptr;
	bool _flagC0 = false;
	float _rotation = 0.0f;
	wxPoint _rotationCenter{-1, -1};
	int _shader = -1;
	int _matrixId = 1;
	float _scaleX = 1.0f;
	float _scaleY = 1.0f;
	bool _flagE0 = false;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_PICTURE_H
