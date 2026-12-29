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

#ifndef VISIONNAIRE_VSPLAYER_MAIN_APP_FUNCTIONS_H
#define VISIONNAIRE_VSPLAYER_MAIN_APP_FUNCTIONS_H

#include "common/events.h"

namespace Visionnaire {

/** Loads the game in the archive and starts it, with or without its intro; false when it cannot be read. */
bool Init(const char *archive, bool playIntro);
/** Ends the game, and sets everything back so that another one can start. */
void CleanUp();
/** Gives an event to the game. */
void HandleEvent(const Common::Event &event);
/** ScummVM pauses or goes on. */
void EnginePause(bool pause);
/** One turn of the main loop; a movie that plays is stepped. */
void ShowFrame();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MAIN_APP_FUNCTIONS_H
