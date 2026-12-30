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

#ifndef VISIONNAIRE_STATICS_H
#define VISIONNAIRE_STATICS_H

namespace Visionnaire {

// The objects that files keep for themselves: made and freed by the engine.
void initBinaryProjectReaderStatics();
void deinitBinaryProjectReaderStatics();
void initTXmlNamesStatics();
void deinitTXmlNamesStatics();
void initXmlProjectReaderStatics();
void deinitXmlProjectReaderStatics();
void initFreetypeFontStatics();
void deinitFreetypeFontStatics();
void initParticleHadukenStatics();
void deinitParticleHadukenStatics();
void initShaderStatics();
void deinitShaderStatics();
void initDiagnosticsStatics();
void deinitDiagnosticsStatics();
void initEventHandlerStatics();
void deinitEventHandlerStatics();
void initArgumentStatics();
void deinitArgumentStatics();
void initCommandStatics();
void deinitCommandStatics();
void initIdStatics();
void deinitIdStatics();
void initVisLuaStatics();
void deinitVisLuaStatics();
void initVisionaireObjectLuaStatics();
void deinitVisionaireObjectLuaStatics();
void initGameControlStatics();
void deinitGameControlStatics();
void initAppFunctionsStatics();
void deinitAppFunctionsStatics();
void initAppGlobalsStatics();
void deinitAppGlobalsStatics();
void initTgWaySystemStatics();
void deinitTgWaySystemStatics();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_STATICS_H
