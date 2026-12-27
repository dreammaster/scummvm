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

#ifndef VISIONNAIRE_VSPLAYER_MAIN_APP_CONFIG_H
#define VISIONNAIRE_VSPLAYER_MAIN_APP_CONFIG_H

// The settings file "config.ini" of the player. Each line is `Name = value` (names in any case, the value is the
// first word after the `=`); lines that start with ' or # are comments.

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

/** What the resolution of the window is (Resolution = Game | Auto | Desktop | <width>x<height>). */
enum class eResolution {
	kGame = 0,
	kAuto = 1,
	kDesktop = 2,
	kSize = 3
};

/** The video interface (Device = OGL | DX9 | DX11). */
enum class eGraphicsInterface {
	kOpenGL = 1,
	kDirectX9 = 2,
	kDirectX11 = 3
};

/** How much is said in the log (LogLevel = Error | Warning | Info | Max). */
enum class eLogLevel {
	kError = 0,
	kWarning = 1,
	kInfo = 2,
	kMax = 3
};

/** The places for the settings of config.ini. */
struct TConfigTargets {
	wxString *language = nullptr;       ///< Language
	wxString *file = nullptr;           ///< File: the game file (a path, with or without "")
	bool *fullscreen = nullptr;         ///< Fullscreen = Yes | No
	bool *resizeable = nullptr;         ///< Resizeable = Yes | No
	bool *intro = nullptr;              ///< Intro = Yes | No
	eResolution *resolution = nullptr;  ///< Resolution
	wxSize *resolutionSize = nullptr;   ///< the size of Resolution = <width>x<height>
	eLogLevel *logLevel = nullptr;      ///< LogLevel
	long *musicVolume = nullptr;        ///< MusicVolume, 0 to 100
	long *soundVolume = nullptr;        ///< SoundVolume
	long *speechVolume = nullptr;       ///< SpeechVolume
	long *movieVolume = nullptr;        ///< MovieVolume
	long *globalVolume = nullptr;       ///< GlobalVolume
	long *brightness = nullptr;         ///< Brightness, 0 to 100
	bool *textureCompression = nullptr; ///< UseTextureCompression = Enabled | Disabled
	bool *textureForWidescreen = nullptr; ///< UseTextureForWidescreen = Yes | No
	eGraphicsInterface *device = nullptr; ///< Device
	bool *lockCursor = nullptr;         ///< LockCursor = Enabled | Disabled
	wxString *password = nullptr;       ///< Password
};

/** "<digits>x<digits>" as a size; false for anything else. */
bool ConvertStringToSize(const wxString &text, wxSize &size);

/** Reads the settings file at `path` into the places; false when there is no such file or a line has no `=`. */
bool LoadConfigFile(const wxString &path, const TConfigTargets &targets);

/**
 * Writes the five volumes (0 to 100) into config.ini in the config directory (MusicVolume, SoundVolume,
 * SpeechVolume, MovieVolume, GlobalVolume, the order of the arguments).
 */
void WriteVolume(int music, int sound, int speech, int movie, int global);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MAIN_APP_CONFIG_H
