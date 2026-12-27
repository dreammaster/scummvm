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

#ifndef VISIONNAIRE_VSPLAYER_TG_OBJECT_H
#define VISIONNAIRE_VSPLAYER_TG_OBJECT_H

#include "visionnaire/vsplayer/particles_game.h"
#include "visionnaire/graphicslib/particle_haduken.h"
#include "visionnaire/vsplayer/managed/tm_object.h"
#include "visionnaire/baselib/t_timer.h"

namespace Visionnaire {

class TGDetectInfo;

class TGObject : public TMObject {
public:
	explicit TGObject(const TVisObjRef &ref);
	~TGObject() override;

	/** Shows or hides the snoop animation (the one shown while the player looks at the
	 *  object with the "snoop" cursor). */
	void ShowSnoopAnimation(bool show) override;
	/** The object's own centre moved by its offset (for the drawing order). */
	int GetCenter() const override;
	/** Draws the object (see TManagedObject::Draw()) with the scene's brightness and its
	 *  shader, and its particle effect. */
	void Draw() override;
	/** Whether a character can walk on it (kObjectIsWalkable). */
	bool IsWalkable() const override;
	/** Its position moved by its offset. */
	wxPoint GetPosition() const override;
	/** Turns a character to the direction the object is to be used from. */
	void AlignCharacter(TVisObjRef &character) const override;
	void AnimationStopped(TGAnimation *animation) override;
	/** A point is in the object when the detection looks for objects, and it is in the
	 *  object's polygon, after the offset and the scroll factor are taken away. */
	bool IsInside(const wxPoint &position, const TGDetectInfo &info) const override;
	using TManagedObject::IsInside;
	/** Draws the snoop animation, when it runs. */
	void DrawSnoopAnimation() override;
	/** Activating also starts the particle effect (when it has one); deactivating ends it. */
	void SetActive(bool active) override;

protected:
	bool _scrolls;
	int _scrollX;
	int _scrollY;
	bool _hasParticles;
	bool _particlesFromScript;
	TGParticleSystem _particleSystem;
	ParticleContainer *_particleContainer;
	TTimer _particleTimer;
	TGAnimation *_snoopAnimation;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_OBJECT_H
