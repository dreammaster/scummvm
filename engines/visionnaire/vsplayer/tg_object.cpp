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

#include "visionnaire/vsplayer/tg_object.h"

#include "visionnaire/vsplayer/handlers/condition_listener.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/tg_detect_info.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/particles.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

// The object starts inactive (TMObject), and is set active when the data says it is shown at the start
// (kObjectConditionNegate) and its condition is not met, or the other way round.
TGObject::TGObject(const TVisObjRef &ref) : TMObject(ref, true) {
	Std::vector<wxPoint> polygon;

	_objRef.GetPoints(kObjectPolygon, polygon);
	SetPolygon(polygon);

	_bypassReachCheck = false;
	_skipFinalPostExecution = false;

	_position = *_objRef.GetPoint(kObjectPosition);
	_center = _objRef.GetInt(kObjectCenter);

	// the scroll factors are in percent; the object only scrolls on its own when one is not 100
	_scrollX = _objRef.GetInt(kObjectScrollFactorX);
	_scrollY = _objRef.GetInt(kObjectScrollFactorY);
	_scrolls = (_scrollX != 100 || _scrollY != 100);
	_scrollX -= 100;
	_scrollY -= 100;
	_sprite.SetParallax(_scrollX, _scrollY);

	_sprite.SetRotation(_objRef.GetFloat(kObjectRotation));
	_sprite.SetRotationCenter(*_objRef.GetPoint(kObjectRotationCenter));
	_sprite.SetScale(_objRef.GetFloat(kObjectScaleX), _objRef.GetFloat(kObjectScaleY));
	_sprite.SetMatrixId(_objRef.GetInt(kObjectMatrixId));
	_sprite.SetShader(_objRef.GetInt(kObjectShaderSet));

	_particleContainer = nullptr;
	_particlesFromScript = false;
	if (g_engineVersion < EngineVersion::k53)
		_hasParticles = !_objRef.GetLink(kObjectParticleSystem).IsEmpty();
	else
		_hasParticles = false;
	_snoopAnimation = nullptr;

	SetActive(IsActiveWithValue(_objRef, kObjectCondition, kObjectConditionNegate, kObjectValue, kObjectValueInt, kObjectValueOperator));
}

TGObject::~TGObject() {
	if (_snoopAnimation) {
		TGAnimation::HideAnimation(_snoopAnimation, this);
		_snoopAnimation = nullptr;
	}

	delete _particleContainer;
}

void TGObject::ShowSnoopAnimation(bool show) {
	TVisObjRef animation = _objRef.GetLink(kObjectSnoopAnimation);

	if (!show) {
		if (_snoopAnimation) {
			TGAnimation::HideAnimation(_snoopAnimation, this);
			_snoopAnimation = nullptr;
		}
		return;
	}

	if (!animation.IsEmpty() && !_snoopAnimation)
		_snoopAnimation = TGAnimation::StartAnimation(animation, this, false, 100.0f, -1);
}

int TGObject::GetCenter() const {
	return _center + _objRef.GetPoint(kObjectOffset)->y;
}

// TODO: particles are not drawn.
void TGObject::Draw() {
	// the colour is the scene's brightness
	float brightness = gameControl()->GetScene()->GetBrightness();

	_color = 0xFFFFFFFF;

	if (brightness != 1.0f) {
		unsigned int level = (unsigned char)(int)(brightness * 255.0f);

		_color = 0xFF000000 | level | (level << 8) | (level << 16);
	}

	// an object that is not shown through a matrix is drawn without them
	bool savedMatrices = false;

	if (_sprite.GetMatrixId() == 0) {
		savedMatrices = matricesActive;
		matricesActive = false;
	}

	// the shader of the object, or the default one when it has none (-1)
	int shader = _objRef.GetInt(kObjectShaderSet);

	if (defaultShader != 0 && shader == -1)
		shader = defaultShader;

	_sprite.SetShader(shader);
	ShaderCallback(shader, &_objRef);

	TManagedObject::Draw();

	if (_active && _hasParticles) {
		if (_particlesFromScript && _particleContainer) {
			_particleContainer->Update(false, vec2(), 0.016666668f, true);

			// moved by the scroll position of the scene, faster than it by the object's own percent
			const FloatPoint &scroll = gameControl()->GetScene()->GetFloatScrollPos();

			graphics->SetOffset(-((float)(_scrollX + 100) * scroll.x) / 100.0f, -((float)(_scrollY + 100) * scroll.y) / 100.0f);
			graphics->MultiplyByMatrix1();
			_particleContainer->Draw();
			graphics->SetOffset(0.0f, 0.0f);
		} else {
			long elapsed = _particleTimer.GetTime();

			if (elapsed > 24) {
				do {
					elapsed -= 25;
					_particleSystem.IncTime();
				} while (elapsed > 25);

				_particleTimer.SetTime();
				_particleTimer.AdjustTimer(-elapsed);
			}

			const wxPoint &scroll = gameControl()->GetScene()->GetScrollPos();

			_particleSystem._scrollX = (float)scroll.x;
			_particleSystem._scrollY = (float)-scroll.y;
			graphics->Draw(_particleSystem, false, true);
		}
	}

	if (_sprite.GetMatrixId() == 0)
		matricesActive = savedMatrices;
}

bool TGObject::IsWalkable() const {
	return _objRef.GetBool(kObjectIsWalkable);
}

wxPoint TGObject::GetPosition() const {
	return *_objRef.GetPoint(kObjectOffset) + _position;
}

void TGObject::AlignCharacter(TVisObjRef &character) const {
	int direction = _objRef.GetInt(kObjectDirection);

	if (direction != -1)
		character.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);
}

void TGObject::AnimationStopped(TGAnimation *animation) {
	if (_snoopAnimation == animation)
		_snoopAnimation = nullptr;
	else
		TManagedObject::AnimationStopped(animation);
}

// An object that is drawn through a matrix (kObjectMatrixId, while invMatrix1 is set) has the point moved back
// through it first - round the scroll position of the scene, so that the matrix works on the point as it is on
// the screen.
bool TGObject::IsInside(const wxPoint &position, const TGDetectInfo &info) const {
	if (!info.flagA)
		return false;

	wxPoint local = position - *_objRef.GetPoint(kObjectOffset);

	if (_sprite.GetMatrixId() != 0 && hasInverseMatrix()) {
		const wxPoint &scroll = gameControl()->GetScene()->GetScrollPos();

		local -= scroll;
		local = transformByInverseMatrix(local);
		local += gameControl()->GetScene()->GetScrollPos();
	}

	// an object that scrolls on its own is further along by that part of the scroll position
	if (_scrolls) {
		const wxPoint &scroll = gameControl()->GetScene()->GetScrollPos();

		local.x += scroll.x * _scrollX / 100;
		local.y += scroll.y * _scrollY / 100;
	}

	return TManagedObject::IsInside(local);
}

// The animation of an object that is drawn through a matrix (kObjectMatrixId, while matrix1 is set) has its
// position moved through the matrix: the centre of the picture, less the scroll position, goes through it, and
// the position is got back from that.
void TGObject::DrawSnoopAnimation() {
	if (!_active || !_snoopAnimation || !_snoopAnimation->IsSpriteIndexValid())
		return;

	TGScene *scene = gameControl()->GetScene();
	wxPoint position = *_objRef.GetPoint(kObjectSnoopAnimationPos);

	if (_sprite.GetMatrixId() != 0 && hasMatrix()) {
		const wxPoint scroll = scene->GetScrollPos();
		TPictureIO *picture = _snoopAnimation->GetCurrentSprite();

		picture->RefreshSprite(false);

		int halfHeight = picture->GetHeight() / 2;
		int halfWidth = picture->GetWidth() / 2;
		wxPoint centre;

		centre.x = halfWidth - scroll.x + position.x;
		centre.y = halfHeight - scroll.y + position.y;

		idVec3 moved = transformByMatrix(centre);

		position.x = (int)((float)scroll.x + moved.x - (float)halfWidth);
		position.y = (int)((float)scroll.y + moved.y - (float)halfHeight);
	}

	if (_scrolls) {
		const wxPoint &scroll = scene->GetScrollPos();

		position.x -= scroll.x * _scrollX / 100;
		position.y -= scroll.y * _scrollY / 100;
	}

	// (drawn without the matrices)
	bool savedMatrices = matricesActive;

	matricesActive = false;
	_snoopAnimation->SetPosition(position, -1.0f);
	_snoopAnimation->Draw(scene->GetSnoopAnimAlpha(), 0xFFFFFFFF, -1);
	matricesActive = savedMatrices;
}

// Switching on an object with particles: a script (field 0x326) builds the container ("return
// particleSystem:new(<script>)" through LuaDoString(), the container of the userdata it returns taken over),
// else a plain TGParticleSystem is initialised from the particle system the object links to.
void TGObject::SetActive(bool active) {
	if (_active == active)
		return;

	if (_hasParticles && active) {
		TVisObjRef particleSystem = _objRef.GetLink(kObjectParticleSystem);

		if (particleSystem.GetStrHolder(kParticleContainerSettings).size() != 0) {
			// the container from the script
			delete _particleContainer;
			_particleContainer = nullptr;

			Common::String code = "return particleSystem:new(";

			code += particleSystem.GetStrHolder(kParticleContainerSettings).mb_str();
			code += ")";
			LuaDoString(code);
			_particleContainer = takeParticleContainer();
			_particlesFromScript = true;
		} else {
			_particleSystem.Init(particleSystem, wxString());

			int width = 0, height = 0;

			gameControl()->GetWindowSize(&width, &height);
			_particleSystem.SetWindowSize(width, height);
		}
	}

	TMObject::SetActive(active);

	if (_currentAnimation && _scrolls)
		_currentAnimation->SetParallax(_scrollX, _scrollY);
}

} // End of namespace Visionnaire
