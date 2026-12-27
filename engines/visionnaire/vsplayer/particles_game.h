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

#ifndef VISIONNAIRE_VSPLAYER_PARTICLES_GAME_H
#define VISIONNAIRE_VSPLAYER_PARTICLES_GAME_H

// Save() and Load() (the editor writes an emitter to a file and reads it) are in particles_file.cpp.

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/particle_system.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TGParticleEmitter : public TParticleEmitter {
public:
	/** Sets the emitter from the particle object `particle` (the fields kParticle...), then lets it run for the lead time of
	 *  its container. False for an empty reference. */
	bool Init(const TVisObjRef &particle);

	/** Writes the settings of the particle object to a file (version 6: ints, floats, the four colour curves, the force,
	 *  the size curve, the texture path in 32-bit characters, the active stages, the tiles curve ...). False if the file
	 *  can not be made. */
	static bool Save(const char *filename, const TVisObjRef &particle);
	/** Reads such a file into the particle object (what a file of an older version does not have is set to a default).
	 *  False if the file can not be opened. */
	static bool Load(const char *filename, TVisObjRef &particle);
};

class TGParticleSystem : public TParticleSystem {
public:
	/** Makes the emitters of the particles of the container `container` (an empty reference makes none: false), each with
	 *  the texture of its particle. The name is not used. */
	bool Init(const TVisObjRef &container, const wxString &name);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_PARTICLES_GAME_H
