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

#ifndef VISIONNAIRE_VSPLAYER_SCRIPTING_LUA_SYSTEM_H
#define VISIONNAIRE_VSPLAYER_SCRIPTING_LUA_SYSTEM_H

// The global `system` of the scripts (lua_system.cpp).

#include "visionnaire/vscommon/scripting/vis_lua.h"

namespace Visionnaire {

/** Makes the global `system` (metatable "Visionaire.TSystem"). */
void lua_open_system(lua_State *state);
/** The `__gc` of the objects of the scripts that need none: it does nothing. */
int graphics_gc(lua_State *state);

/** The memory of the video card the textures take, in bytes. */
unsigned long getGPUMem();
/** The memory the process takes. */
unsigned long getProcessMem();

/** The classes of the drawing (sprite, framebuffer, buffer, movie) and the global `graphics` (lua_graphics.cpp). */
void luaopen_Graphics(lua_State *state);
void luaopen_GraphicsObject(lua_State *state);

/**
 * The Lua side of the drawing: the classes of the drawing, `sha1`, `graphics`, `system`, `setDelay`. The Box2D
 * bindings (tolua_b2_open, a third-party library) are not here.
 */
void InitDrawLua(lua_State *state);
int lua_sha1(lua_State *state);
int lua_setDelay(lua_State *state);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_SCRIPTING_LUA_SYSTEM_H
