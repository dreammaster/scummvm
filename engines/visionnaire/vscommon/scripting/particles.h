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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_PARTICLES_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_PARTICLES_H

// The script side of the particle containers (particles.cpp): the global `particleSystem`.

namespace Visionnaire {

class ParticleContainer;

/** Takes the container of the userdata that a script left on the stack (the result of `particleSystem:new{...}`): the
 *  userdata no longer owns it, so the caller does. Null (and nothing taken off the stack) when the top is no container. */
ParticleContainer *takeParticleContainer();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_PARTICLES_H
