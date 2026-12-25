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

/*
 * E_7878.C — empty overlay module (VROOMM overlay segment 7878)
 *
 * Occupies overlay segment 7878: the lone empty between the region encoder
 * (rgnenc, 7735) and the windowed cursor loader (wcursor, 7879). Only the
 * link-order POSITION is load-bearing.
 *
 * An empty, overlay-eligible CODE segment S7878_TEXT; TLINK /o emits the
 * header-only resident stub + 16-byte pool slot itself.
 */

namespace Krondor {
namespace Src {

} // namespace Src
} // namespace Krondor
