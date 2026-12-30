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

#include "visionnaire/graphicslib/picture.h"

#include "visionnaire/baselib/file.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/graphicslib/t_framebuffer.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/graphicslib/picture.cpp";

TPaintControl *TPictureIO::s_pPaintControl = nullptr;
Std::vector<TPictureIO *> *TPictureIO::_loadFailedPics = nullptr;
wxCriticalSection TPictureIO::RetryFailedPicturesSection;
wxCriticalSection TPictureIO::_mutexStatus;
bool TPictureIO::s_bTestCacheFileTime = false;

// Every picture that was noted gets another try (its failed flag is cleared); one that failed while it was
// preloaded (status 5) is set back to "not preloading" and gets no memory block; then the list is emptied.
void TPictureIO::RetryFailedPicturesLoad() {
	wxCriticalSectionLocker lock(RetryFailedPicturesSection);

	for (size_t i = 0; i < _loadFailedPics->size(); i++) {
		TPictureIO *picture = (*_loadFailedPics)[i];

		picture->_flag90 = false;

		if (graphics && !graphics->GetPreloadedPicManager()->HasQueuedPictures())
			continue;

		int status;

		{
			wxCriticalSectionLocker statusLock(_mutexStatus);
			status = static_cast<int>(picture->_preloadingStatus);
		}

		if (status == 5) {
			{
				wxCriticalSectionLocker statusLock(_mutexStatus);
				picture->_preloadingStatus = ePreloadingStatus::NotPreloading;
			}

			picture->SetMemoryBlock(nullptr);
		}
	}

	_loadFailedPics->clear();
}

void TPictureIO::TestCacheFileTime(bool enable) {
	s_bTestCacheFileTime = enable;
}

void TPictureIO::ReleaseSpriteHandle() {
	graphics->GetPreloadedPicManager()->StopPreloading(this);
	if (_spriteHandle) {
		_spriteHandle->Release();
		if (_spriteHandle->GetRefCount() == 0) {
			graphics->OnSpriteHandleReleased(_spriteHandle);
		}
		_spriteHandle = nullptr;
		wxCriticalSectionLocker lock(_mutexStatus);
		_preloadingStatus = ePreloadingStatus::NotPreloading;
	}
	_flag90 = false;
	_flagC0 = false;
}

TPictureIO::TPictureIO() {
	_scaleX = 1.0f;
	_scaleY = 1.0f;
}

TPictureIO::TPictureIO(const TSprite &sprite, bool ownsSprite) {
	_ownsSprite = ownsSprite;
	if (static_cast<const TSprite &>(*this) == sprite) {
		_preloadFile = nullptr;
		return;
	}
	ReleaseSpriteHandle();
	_width = 0;
	_height = 0;
	ClearMemData();
	TSprite::Set(sprite);
	_preloadFile = nullptr;
	_preloadFormat = nullptr;
}

TPictureIO::~TPictureIO() {
	{
		wxCriticalSectionLocker lock(RetryFailedPicturesSection);
		auto it = Common::find(_loadFailedPics->begin(), _loadFailedPics->end(), this);
		if (it != _loadFailedPics->end())
			_loadFailedPics->erase(it);
	}
	ReleaseSpriteHandle();
	_width = 0;
	_height = 0;
	ClearMemData();
}

TPictureIO &TPictureIO::operator=(const TPictureIO &other) {
	if (this != &other) {
		Set(other);
	}
	return *this;
}

void TPictureIO::Set(const TSprite &sprite) {
	if (static_cast<const TSprite &>(*this) == sprite)
		return;
	ReleaseSpriteHandle();
	_width = 0;
	_height = 0;
	ClearMemData();
	TSprite::Set(sprite);
}

void TPictureIO::Clear() {
	ReleaseSpriteHandle();
	_width = 0;
	_height = 0;
	ClearMemData();
}

// Lets go of the sprite (the backend frees it at 0 references); not the pixels.
void TPictureIO::RemoveSprite() {
	graphics->GetPreloadedPicManager()->StopPreloading(this);

	if (_spriteHandle) {
		_spriteHandle->Release();

		if (_spriteHandle->GetRefCount() == 0)
			graphics->OnSpriteHandleReleased(_spriteHandle);

		_spriteHandle = nullptr;

		wxCriticalSectionLocker lock(_mutexStatus);
		_preloadingStatus = ePreloadingStatus::NotPreloading;
	}
}

// "%s_%d_%d_%d_%d" with the full path, 0, the transparency mode, the transparent color (only in the color key
// mode, else 0) and _flagC0; with s_bTestCacheFileTime "%s_%d_%d_%d_%d_%d", where the last is the modification
// time of the file in seconds.
wxString TPictureIO::GetSpriteName() const {
	int color = (GetTransparency() == eTransparencyMode::kColorKey) ? static_cast<int>(GetTransparentColor()) : 0;
	wxString name = GetPath().GetFullPath() + wxString(Common::String::format("_0_%d_%d_%d", static_cast<int>(GetTransparency()),
		color, _flagC0 ? 1 : 0));

	if (s_bTestCacheFileTime)
		name += wxString(Common::String::format("_%d", static_cast<int>(TFile::GetFileTime(GetPath()) / 1000)));

	return name;
}

void TPictureIO::SetParallax(int x, int y) {
	_parallaxX = x;
	_parallaxY = y;
}

bool TPictureIO::LoadSpriteFromCache() {
	wxString name = GetSpriteName();
	TSpriteHandle *handle = graphics->GetSpriteFromCache(name);
	if (!handle)
		return false;
	handle->AddRef();
	_spriteHandle = handle;
	_flag90 = false;
	DropMemData();
	SetImageSize(handle->width, handle->height);
	return true;
}

TPictureFormat *(*g_createPictureFormat)(TPictureKind kind) = nullptr;

TPictureFormat *CreatePictureFormat(TPictureKind kind) {
	if (g_createPictureFormat) {
		if (TPictureFormat *format = g_createPictureFormat(kind))
			return format;
	}

	switch (kind) {
	case TPictureKind::kPNG:
		return new TPicturePNG();
	case TPictureKind::kWebP:
#ifdef USE_WEBP
		return new TPictureWebP();
#else
		warning("This build of ScummVM cannot show WebP pictures");
		return new TPictureFormatStub();
#endif
	case TPictureKind::kJPG:
		return new TPictureJPG();
	case TPictureKind::kGIF:
		return new TPictureGIF();
	case TPictureKind::kPCX:
		return new TPicturePCX();
	}

	return nullptr;
}

// The format is told from the first four bytes of the file: "RIFF" is a WebP, and "PNG" in the last three bytes
// is a PNG (whatever the first byte is); else from the first three letters of the extension that `name` has.
bool TPictureIO::GetFormat(TFile &file, TPictureFormat **outFormat, const wxString &name) const {
	wxString extension = name.Mid(0, 3);

	*outFormat = nullptr;
	file.Seek(0, 0);

	if (file.GetFileLength() > 4) {
		char magic[4];

		file.ReadByte(magic[0]);
		file.ReadByte(magic[1]);
		file.ReadByte(magic[2]);
		file.ReadByte(magic[3]);

		bool riff = (magic[0] == 'R');

		if (riff && magic[1] == 'I') {
			if (magic[2] == 'F' && magic[3] == 'F') {
				*outFormat = CreatePictureFormat(TPictureKind::kWebP);
				return true;
			}
		} else if (magic[1] == 'P') {
			if (magic[2] == 'N' && magic[3] == 'G') {
				*outFormat = CreatePictureFormat(TPictureKind::kPNG);
				return true;
			}
		}
	}

	if (extension.CmpNoCase(wxString("PNG")) == 0)
		*outFormat = CreatePictureFormat(TPictureKind::kPNG);
	else if (extension.CmpNoCase(wxString("WEB")) == 0)
		*outFormat = CreatePictureFormat(TPictureKind::kWebP);
	else if (extension.CmpNoCase(wxString("JPG")) == 0)
		*outFormat = CreatePictureFormat(TPictureKind::kJPG);
	else if (extension.CmpNoCase(wxString("GIF")) == 0)
		*outFormat = CreatePictureFormat(TPictureKind::kGIF);
	else if (extension.CmpNoCase(wxString("PCX")) == 0)
		*outFormat = CreatePictureFormat(TPictureKind::kPCX);

	return *outFormat != nullptr;
}

// Opens the file of the picture (through the composed files), makes the format and reads the size. The picture
// is then a loaded image; a transparency of "any" becomes alpha.
bool TPictureIO::LoadHeader(TFile &file, TPictureFormat **outFormat) {
	if (!TComposedFileManager::Open(file, GetPath()))
		return false;

	if (!GetFormat(file, outFormat, GetPath().GetExt()))
		return false;

	int width;
	int height;

	if (!(*outFormat)->ReadHeader(file, &width, &height))
		return false;

	SetLoadedImage();

	if (GetTransparency() == eTransparencyMode::kAny)
		SetTransparency(eTransparencyMode::kAlpha, 0);

	SetImageSize(width, height);
	return true;
}

// Reads the header, makes the memory (RGBA) and reads the pixels.
bool TPictureIO::ReadPictureFile() {
	TFile file;
	TPictureFormat *format = nullptr;
	bool result = false;

	if (GetPath().IsOk() && wxLog::loglevel > 2)
		wxLog::logexpanded("loading image '%s'", GetPath().GetFullPath().mb_str().c_str());

	if (!LoadHeader(file, &format)) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded("Error reading header from image %s", GetPath().GetFullName().mb_str().c_str());
	} else {
		x_assert(format != nullptr, "format != NULL", kSourceFile, 0x28E);

		if (InitMemory(true)) {
			if (format->ReadData(file, *this)) {
				result = true;
			} else if (wxLog::loglevel > 0) {
				wxLog::logexpanded("Error reading data from image %s", GetPath().GetFullName().mb_str().c_str());
			}
		}
	}

	delete format;
	return result;
}

// A picture whose size is not known yet (and that has a path, and has not failed) has its header read; it has
// failed if the size is still not there. Always true.
bool TPictureIO::EnsureSizeValid() {
	if (GetWidth() != 0 || GetPathNonConst().size() == 0 || _flag90)
		return true;

	TTimer timer;
	TFile file;
	TPictureFormat *format = nullptr;

	LoadHeader(file, &format);
	delete format;

	if (GetWidth() == 0)
		_flag90 = true;

	if (wxLog::loglevel > 2)
		wxLog::logexpanded("size valid '%s', %dms", GetPath().GetFullPath().mb_str().c_str(), static_cast<int>(timer.GetTime()));

	return true;
}

// The size of the picture at the path of `sprite` goes to `sprite` (the picture takes the path of `sprite`
// first).
bool TPictureIO::LoadRect(TSprite &sprite) {
	TFile file;
	TPictureFormat *format = nullptr;

	SetPath(TCharHolder(sprite.GetPath()));

	bool result = LoadHeader(file, &format);

	if (result) {
		// (the original sets the transparency of the picture to its own here, not of `sprite`: nothing changes)
		if (sprite.GetTransparency() == eTransparencyMode::kAny)
			SetTransparency(GetTransparency(), 0);

		sprite.SetImageSize(GetWidth(), GetHeight());
	}

	file.Close();
	delete format;
	return result;
}

// The picture is the frame buffer (a sprite of one part that is the whole of it).
bool TPictureIO::CreateFromFramebuffer(TFramebuffer *framebuffer) {
	TSpriteHandle *handle = new TSpriteHandle();
	TSpritePartHandle *part = new TSpritePartHandle();

	part->left = 0;
	part->top = 0;
	part->right = framebuffer->width;
	part->bottom = framebuffer->height;
	handle->parts.push_back(part);
	_spriteHandle = handle;
	TakePixels(nullptr, framebuffer->width, framebuffer->height, 4);
	SetImageSize(framebuffer->width, framebuffer->height);
	return true;
}

// The pixels in memory become a sprite of the backend: if `preload` is not set the cache is looked in first (the
// pixels are not needed then); a new sprite gets the transparency bitmap (if `_ownsSprite` is set and the
// transparency is a colour key or alpha) and is put in the cache.
bool TPictureIO::CreateSprite(bool preload) {
	if (!GetMemoryData())
		return false;

	bool result = false;
	bool found = false;

	if (!preload) {
		TSpriteHandle *cached = graphics->GetSpriteFromCache(GetSpriteName());

		if (cached) {
			cached->AddRef();
			_spriteHandle = cached;
			_flag90 = false;
			DropMemData();
			SetImageSize(cached->width, cached->height);
			result = true;
			found = true;
		}
	}

	if (!found) {
		result = graphics->CreateSprite(&_spriteHandle, GetMemoryData(), _width, _height, GetBytesPerPixel(), GetPitch(),
		                                _flagC0);

		if (result) {
			x_assert(_spriteHandle != nullptr, "m_pSprite != NULL", kSourceFile, 0x1CC);

			eTransparencyMode mode = GetTransparency();

			if (_ownsSprite && (mode == eTransparencyMode::kColorKey || mode == eTransparencyMode::kAlpha) && _spriteHandle) {
				unsigned char *bitmap = nullptr;
				int rowBytes = 0;

				if (CreateTransparencyBitmap(GetTransparentColor(), GetTransparency(), &bitmap, rowBytes)) {
					_spriteHandle->transparencyBitmap = bitmap;
					_spriteHandle->bitmapRowBytes = rowBytes;
				}
			}

			graphics->AddToCache(GetSpriteName(), _spriteHandle);
		}

		if (!preload) {
			ReleasePixels();
		}
	} else {
		SetMemoryBlock(nullptr);
	}

	if (!graphics->GetPreloadedPicManager()->HasQueuedPictures())
		return result;

	ePreloadingStatus status = GetPreloadingStatus();

	if (status != ePreloadingStatus::NotPreloading)
		graphics->GetPreloadedPicManager()->ReleasePicture(this);

	return result;
}

// The picture is these pixels, made a sprite at once; the pixels are the caller's.
bool TPictureIO::CreateSprite(void *pixels, int width, int height, int bpp) {
	TakePixels(static_cast<char *>(pixels), width, height, bpp);
	SetImageSize(width, height);
	CreateSprite(true);
	DropMemData();
	return true;
}

// An empty sprite of that size, made by the backend. (The original returns -1 whatever happens; nothing calls
// it.)
bool TPictureIO::CreateEmptySprite(int width, int height, int bpp, bool /*preload*/) {
	graphics->CreateSprite(&_spriteHandle, nullptr, width, height, bpp, bpp * width, true);
	x_assert(_spriteHandle != nullptr, "m_pSprite != NULL", kSourceFile, 0x453);
	SetImageSize(width, height);

	TSpriteHandle *handle = _spriteHandle;
	eTransparencyMode mode = GetTransparency();

	if (_ownsSprite && (mode == eTransparencyMode::kColorKey || mode == eTransparencyMode::kAlpha) && handle) {
		unsigned char *bitmap = nullptr;
		int rowBytes = 0;

		if (CreateTransparencyBitmap(GetTransparentColor(), GetTransparency(), &bitmap, rowBytes)) {
			handle->transparencyBitmap = bitmap;
			handle->bitmapRowBytes = rowBytes;
		}
	}

	return true;
}

bool TPictureIO::CreateSpriteTexture(const wxFileName &file) {
	_flagC0 = true;

	wxFileName path = file;

	path.NormalizePath();
	return LoadPicture(path, eLoadSetting::Normal);
}

// The data of a picture whose header PreparePreloaderLoad() read: made into memory and read from the file; the
// file and the format are let go of in any case.
bool TPictureIO::FinishPreloaderRead(int result) {
	TTimer unused;
	bool ok = false;

	(void)unused;
	(void)result;

	if (_preloadFormat && InitMemory(true)) {
		if (_preloadFormat->ReadData(*_preloadFile, *this)) {
			ok = true;
		} else if (wxLog::loglevel > 0) {
			wxLog::logexpanded("Error reading data from image %s", GetPath().GetFullName().mb_str().c_str());
		}
	}

	CleanupPreloader();
	return ok;
}

void TPictureIO::CleanupPreloader() {
	delete _preloadFormat;
	_preloadFormat = nullptr;
	delete _preloadFile;
	_preloadFile = nullptr;
}

// The size of the picture (height << 32 | width) once its header is read, -1 if it is not readable (the picture
// is marked as failed and noted for RetryFailedPicturesLoad()).
unsigned long long TPictureIO::PreparePreloaderLoad(wxFileName file) {
	SetPath(TCharHolder(file.GetFullPath()));

	if (_flag90 || !GetPathNonConst().IsOk())
		return ~0ULL;

	if (!_preloadFile) {
		_preloadFile = new TFile();
		x_assert(_preloadFile != nullptr, "m_preloadFile != NULL", kSourceFile, 0x21E);

		if (GetPath().IsOk() && wxLog::loglevel > 2)
			wxLog::logexpanded("loading image '%s'", GetPath().GetFullPath().mb_str().c_str());

		if (!LoadHeader(*_preloadFile, &_preloadFormat)) {
			CleanupPreloader();
			_flag90 = true;
			noteFailedLoad();
			return ~0ULL;
		}

		x_assert(_preloadFormat != nullptr, "m_preloadFormat != NULL", kSourceFile, 0x226);
	}

	return static_cast<unsigned long long>(static_cast<unsigned>(GetWidth())) |
	       (static_cast<unsigned long long>(static_cast<unsigned>(GetHeight())) << 32);
}

/** The picture is put in the list of the ones that RetryFailedPicturesLoad() looks at (once). */
void TPictureIO::noteFailedLoad() {
	wxCriticalSectionLocker lock(RetryFailedPicturesSection);

	if (Common::find(_loadFailedPics->begin(), _loadFailedPics->end(), this) == _loadFailedPics->end())
		_loadFailedPics->push_back(this);
}

// Loads the picture of the file: the sprite cache is looked in first (Normal), else the file is read (and made a
// sprite unless MemoryOnly).
bool TPictureIO::LoadPicture(wxFileName file, eLoadSetting loadSetting) {
	TTimer timer;

	timer.SetTime();
	SetPath(TCharHolder(file.GetFullPath()));

	if (_flag90)
		return false;

	if (!GetPathNonConst().IsOk())
		return false;

	if (!GetMemoryBlock())
		SetMemoryBlock(graphics->GetMainMemBlock());

	if (loadSetting == eLoadSetting::Normal) {
		TSpriteHandle *cached = graphics->GetSpriteFromCache(GetSpriteName());

		if (cached) {
			cached->AddRef();
			_spriteHandle = cached;
			_flag90 = false;
			DropMemData();
			SetImageSize(cached->width, cached->height);
			return true;
		}
	}

	bool result = ReadPictureFile();
	long spriteTime = 0;

	if (!result) {
		DropMemData();
	} else if (loadSetting != eLoadSetting::MemoryOnly) {
		timer.GetTime();
		timer.SetTime();
		result = CreateSprite(loadSetting != eLoadSetting::Normal);
		spriteTime = timer.GetTime();
	}

	if (wxLog::loglevel > 2)
		wxLog::logexpanded("%dms for %s %dms to read", static_cast<int>(timer.GetTime()), GetPath().GetFullPath().mb_str().c_str(),
		                   static_cast<int>(spriteTime));

	_flag90 = !result;
	noteFailedLoad();
	return result;
}

bool TPictureIO::RefreshSprite(bool force) {
	if (!_spriteHandle && !_flag90 && GetPathNonConst().IsOk()) {
		{
			wxCriticalSectionLocker lock(_mutexStatus);
			_preloadingStatus = ePreloadingStatus::NotPreloading;
		}

		LoadPicture(GetPath(), force ? eLoadSetting::ForceReload : eLoadSetting::Normal);
	}

	return _spriteHandle != nullptr;
}

// Looks at the bit for the 4 x 4 pixels the point is in, in the transparency bitmap of the sprite (a sprite
// without one is not transparent anywhere); a mirrored sprite is looked at from the other side.
bool TPictureIO::IsTransparent(const wxPoint &point) const {
	if (!_spriteHandle || !_spriteHandle->transparencyBitmap)
		return false;

	int x = point.x;
	int y = point.y;

	if (IsMirrored())
		x = _spriteHandle->width - x;

	x >>= 2;
	y >>= 2;

	unsigned char byte = _spriteHandle->transparencyBitmap[(static_cast<unsigned>(x) >> 3) + _spriteHandle->bitmapRowBytes * y];

	return (byte & (1 << (x & 7))) != 0;
}

bool TPictureIO::SavePicture(const wxFileName &file, bool webp) const {
	TPictureFormat *format = CreatePictureFormat(webp ? TPictureKind::kWebP : TPictureKind::kPNG);
	bool result = WritePicture(*format, file);

	delete format;
	return result;
}

bool TPictureIO::WritePicture(TPictureFormat &format, const wxFileName &file) const {
	return format.Write(file, const_cast<TPictureIO &>(*this), _width, _height, GetBytesPerPixel(), IsLoadedImage());
}

wxRect TPictureIO::GetDestRect() const {
	return _destRect;
}

void TPictureIO::PreparePaint(wxRect &sourceRect, FloatRect &destRect) {
	x_assert(s_pPaintControl != nullptr, "s_pPaintControl != NULL", kSourceFile, 0x392);

	const wxPoint &origin = s_pPaintControl->GetOrigin();
	const FloatPoint &scroll = s_pPaintControl->GetFloatScrollPos();
	wxPoint position = GetPosition();

	// where it is on the screen: the parallax moves it by that part (percent) of the scroll position
	float x = static_cast<float>(origin.x + position.x) - static_cast<float>(_parallaxX) * scroll.x / 100.0f;
	float y = static_cast<float>(origin.y + position.y) - static_cast<float>(_parallaxY) * scroll.y / 100.0f;
	float width = GetSizedWidth();
	float height = GetSizedHeight();

	_destRect.x = static_cast<int>(x);
	_destRect.y = static_cast<int>(y);
	_destRect.width = static_cast<int>(width);
	_destRect.height = static_cast<int>(height);

	sourceRect.x = 0;
	sourceRect.y = 0;
	sourceRect.width = GetWidth();
	sourceRect.height = GetHeight();

	// (the original moves the rectangle by the part of the position behind the point and takes it off at the right and
	// bottom, with a difference of two equal numbers each time: nothing changes)

	if (IsMirrored())
		sourceRect.x = GetWidth() - sourceRect.width - sourceRect.x;

	destRect.x = x - scroll.x;
	destRect.y = y - scroll.y;
	destRect.width = width;
	destRect.height = height;
}

unsigned long TPictureIO::GetSpriteMemSize() const {
	if (!_spriteHandle)
		return 0;

	return static_cast<unsigned long>(graphics->GetSpriteMemSize(_spriteHandle));
}

TSpriteHandle *TPictureIO::GetSpriteHandle() const {
	return _spriteHandle;
}

void TPictureIO::SetPreloadingStatus(ePreloadingStatus status) {
	wxCriticalSectionLocker lock(_mutexStatus);
	_preloadingStatus = status;
}

TPictureIO::ePreloadingStatus TPictureIO::GetPreloadingStatus() {
	wxCriticalSectionLocker lock(_mutexStatus);
	return _preloadingStatus;
}

void TPictureIO::SetPreloader(TPicturePreloader *preloader) {
	_preloader = preloader;
}

TPicturePreloader *TPictureIO::GetPreloader() {
	return _preloader;
}

// Draws the picture in `destRect` (screen pixels), whole, not turned or scaled; through the matrices (matrix 1).
void TPictureIO::DrawWithDestRect(const wxRect &destRect, float alpha, unsigned int color) {
	if (!RefreshSprite(false))
		return;

	wxRect source{0, 0, GetWidth(), GetHeight()};
	FloatRect dest{static_cast<float>(destRect.x), static_cast<float>(destRect.y), static_cast<float>(destRect.width),
	               static_cast<float>(destRect.height)};
	wxPoint center{-1, -1};

	graphics->Draw(_spriteHandle, source, dest, alpha, IsMirrored(), color, -1, 0.0f, center, 1.0f, 1.0f, 1);
}

// Draws part of the picture, not turned. NOTE: the original passes the scale (1, 0), harmless because this is
// only used in text batches, which ignore the scale.
void TPictureIO::DrawWithSrcRect(const wxRect &srcRect, float alpha, unsigned int color) {
	if (!RefreshSprite(false))
		return;

	int savedWidth = GetWidth();
	int savedHeight = GetHeight();
	wxRect source = srcRect;
	FloatRect dest;
	wxPoint center{-1, -1};

	SetImageSize(srcRect.width, srcRect.height);
	PreparePaint(source, dest);
	SetImageSize(savedWidth, savedHeight);
	source.x += srcRect.x;
	source.y += srcRect.y;

	graphics->Draw(_spriteHandle, source, dest, alpha, IsMirrored(), color, -1, 0.0f, center, 1.0f, 0.0f, 1);
}

// (The colour is not used.)
void TPictureIO::DrawWithLightMap(float alpha, unsigned int /*color*/, void *lightMap) {
	if (!RefreshSprite(false))
		return;

	wxRect source;
	FloatRect dest;

	PreparePaint(source, dest);
	graphics->DrawWithLightMap(_spriteHandle, source, dest, alpha, IsMirrored(), lightMap, wxPoint{0, 0});
}

// Draws the picture with what it has been given: shader, rotation (and its centre), scale and matrix.
void TPictureIO::Draw(float alpha, unsigned int color) {
	if (!RefreshSprite(false))
		return;

	wxRect source;
	FloatRect dest;

	PreparePaint(source, dest);
	graphics->Draw(_spriteHandle, source, dest, alpha, IsMirrored(), color, _shader, _rotation, _rotationCenter, _scaleX,
	               _scaleY, _matrixId);
}

void TPictureIO::initStatics() {
	TPictureIO::_loadFailedPics = new Std::vector<TPictureIO *>();
}

void TPictureIO::deinitStatics() {
	delete TPictureIO::_loadFailedPics;
	TPictureIO::_loadFailedPics = nullptr;
}

} // End of namespace Visionnaire
