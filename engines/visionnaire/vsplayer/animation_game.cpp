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

#include "visionnaire/vsplayer/animation_game.h"

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/handlers/th_animation.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/animationGame.cpp";

// The table of the TSAnimation records (the running state of an animation) in the
// game data.
static const int kAnimationStateTable = 0x1A;

Std::list<TGAnimation *> *TGAnimation::RunningAnimations = nullptr;
wxString *TGAnimation::EventHandlerAnimStarted = nullptr;
wxString *TGAnimation::EventHandlerAnimStopped = nullptr;

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

// Whether the animation trace messages are switched on (bit 0 of g_traceFlags and
// a log level above 1).
static bool tracing() {
	return (g_traceFlags & 1) && wxLog::loglevel > 1;
}

static bool sameId(const TVisObjRef &first, const TVisObjRef &second) {
	return memcmp(first.GetId(), second.GetId(), 4) == 0;
}

// The trace messages name an animation by the name and id of its data object; some
// add the id of its running state ("active id").
static void traceAnimation(const char *format, const TVisObjRef &data) {
	if (tracing())
		wxLog::logexpanded(format, data.GetName().mb_str(), PackVisId(data.GetId()));
}

static void traceAnimation(const char *format, const TVisObjRef &state, const TVisObjRef &data) {
	if (tracing())
		wxLog::logexpanded(format, data.GetName().mb_str(), PackVisId(state.GetId()),
		                   PackVisId(data.GetId()));
}

static void callEventHandler(const char *debugName, const wxString &handler, const TVisObjRef &state) {
	LuaDebugName(debugName);
	LuaExecuteEventHandler(Common::String((const char *)handler.mb_str()), state);
}

// The frame/shader a picture is drawn with: the object's own shader, or the
// default one when it has none.
static int shaderOf(int shader) {
	if (shader == -1 && defaultShader != 0)
		return defaultShader;
	return shader;
}

// The running animation (in the list) that plays the data object, or the end.
static Std::list<TGAnimation *>::iterator findByData(Std::list<TGAnimation *> &animations,
                                                     const TVisObjRef &dataObject) {
	for (auto it = animations.begin(); it != animations.end(); ++it) {
		if (sameId((*it)->GetDataObject(), dataObject))
			return it;
	}
	return animations.end();
}

// TODO: 3D model and Spine animations are not implemented.
TGAnimation::TGAnimation(const TVisObjRef &active, const TVisObjRef &animation)
	: TCAnimation(active, animation) {
	_data.GetLinks(kAnimationPropertyFrames, TypeOrder::kValue0, _frames);

	// the object the animation belongs to; an outfit's animations belong to its
	// character
	_ownerObject = _data.GetParent();
	if (_ownerObject.GetId()[3] == 0x11)
		_ownerObject = _ownerObject.GetParent();
}

TGAnimation::~TGAnimation() {
	graphics->GetPreloadedPicManager()->StopPreloading(_sprites);
	NotifyOwnersAnimationFinished();
}

void TGAnimation::Start(bool reverse, float scale) {
	TCAnimation::Start(reverse, scale);

	if (!EventHandlerAnimStarted->IsEmpty())
		callEventHandler("AnimationStartedHook", *EventHandlerAnimStarted, _state);
}

bool TGAnimation::CanRemoveCurrentSprite() const {
	if (_state.GetBool(kAnimationPreloaded))
		return false;
	if (_state.GetInt(kAnimationLoops) != 1)
		return false;
	if (_state.GetInt(kAnimationCurrentSpriteIndex) == -1)
		return false;
	return !IsLoopRandom();
}

// Every frame of the animation that is for the sprite just selected plays its sound and starts its action.
void TGAnimation::NextSpriteSelected() const {
	int index = _state.GetInt(kAnimationCurrentSpriteIndex);

	for (TVisionaireObject *frame : _frames) {
		if (frame->GetInt(kAnimationFrameIndex) != index)
			continue;

		wxFileName sound = frame->GetPath(kAnimationFrameSound);
		TVisObjRef scene = gameControl()->GetGameSystem()->GetGame().GetLink(kGameCurrentScene);

		// The sound is only played when what the animation belongs to is on the
		// shown scene: a character that is on it, an object that is not on a scene
		// (or on the shown one); anything else always.
		bool playSound = true;
		int ownerType = _ownerObject.GetId()[3];

		if (ownerType == 0) {
			playSound = _ownerObject.GetLink(kCharacterScene) == scene;
		} else if (ownerType == 6) {
			TVisObjRef parent = _ownerObject.GetParent();

			playSound = parent.GetId()[3] != 4 || parent == scene;
		}

		if (sound.IsOk() && playSound) {
			int volume = frame->GetInt(kAnimationFrameSoundVolume);
			int balance = frame->GetInt(kAnimationFrameSoundBalance);

			if (g_engineVersion >= EngineVersion::k503)
				gameControl()->GetSoundManager()->Play(sound, TVisObjRef(), volume, balance, false, TSoundTypeEnum::kSound, 0, 0);
			else
				gameControl()->GetSoundManager()->Play(sound, volume, balance, false, TSoundTypeEnum::kSound, true, 0);
		}

		TVisObjRef action(frame->GetLink(kAnimationFrameAction));

		if (!action.IsEmpty()) {
			// the action is named after the animation and the frame it is started for
			const Common::String name = Common::String::format("%s: Frame #%d", _state.GetName().mb_str(), (int)index + 1);

			action.SetName(TCharHolder(wxString(name)));
			TGAction::AddRunningAction(action);
		}
	}
}

void TGAnimation::NotifyOwnersAnimationFinished() {
	// (an owner may detach itself from the animation while it is told)
	Std::vector<TAnimationOwner *> owners = _owners;

	for (TAnimationOwner *owner : owners)
		owner->AnimationStopped(this);
	_owners.clear();
}

void TGAnimation::DetachOwner(TAnimationOwner *owner) {
	auto it = Common::find(_owners.begin(), _owners.end(), owner);

	if (it == _owners.end()) {
		x_assert(false, "false", kSourceFile, 0x72);
		return;
	}
	_owners.erase(it);
}

void TGAnimation::SetParallax(int x, int y) {
	for (TPictureIO *sprite : _sprites)
		sprite->SetParallax(x, y);
}

void TGAnimation::Prepare() {
	if (_currentSprite)
		_currentSprite->RefreshSprite(false);
}

void TGAnimation::Draw(float alpha, unsigned int color, int /*frame*/) {
	if (!_currentSprite)
		return;

	wxPoint savedPosition = _currentSprite->GetPosition();

	// The pictures that follow are to be preloaded next, in order, once the one
	// after the shown one is being preloaded at all.
	int index = _state.GetInt(kAnimationCurrentSpriteIndex);

	if (index >= 0 && (size_t)index + 1 < _sprites.size()) {
		TPictureIO *next = _sprites[index + 1];

		if (next->GetPreloadingStatus() != TPictureIO::ePreloadingStatus::NotPreloading) {
			next->SetPreloadPriority(0);
			if ((size_t)index + 2 < _sprites.size())
				_sprites[index + 2]->SetPreloadPriority(1);
		}
	}

	wxPoint position = GetCurrentSpritePosition();

	// What the sprite is drawn with comes from the object the animation belongs to.
	switch (_ownerObject.GetId()[3]) {
	case 6: {
		// a scene object
		_currentSprite->SetRotation(_ownerObject.GetFloat(kObjectRotation));
		_currentSprite->SetRotationCenter(*_ownerObject.GetPoint(kObjectRotationCenter));
		_currentSprite->SetScale(_ownerObject.GetFloat(kObjectScaleX), _ownerObject.GetFloat(kObjectScaleY));

		int shader = shaderOf(_ownerObject.GetInt(kObjectShaderSet));

		_currentSprite->SetShader(shader);
		ShaderCallback(shader, &_ownerObject);
		_currentSprite->SetMatrixId(_ownerObject.GetInt(kObjectMatrixId));
		position += *_ownerObject.GetPoint(kObjectOffset);
		break;
	}

	case 2: {
		// a button
		_currentSprite->SetRotation(_ownerObject.GetFloat(kButtonRotation));
		_currentSprite->SetRotationCenter(*_ownerObject.GetPoint(kButtonRotationCenter));
		_currentSprite->SetScale(_ownerObject.GetFloat(kButtonScaleX), _ownerObject.GetFloat(kButtonScaleY));
		_currentSprite->SetMatrixId(_ownerObject.GetInt(kButtonMatrixId));

		int shader = shaderOf(_ownerObject.GetInt(kButtonShaderSet));

		_currentSprite->SetShader(shader);
		ShaderCallback(shader, &_ownerObject);
		break;
	}

	case 0: {
		// a character
		int shader = shaderOf(_ownerObject.GetInt(kCharacterShaderSet));

		_currentSprite->SetShader(shader);
		ShaderCallback(shader, &_ownerObject);
		break;
	}

	default:
		break;
	}

	_currentSprite->SetPosition(position, _state.GetFloat(kAnimationSize));
	_currentSprite->Draw(alpha, color);
	_currentSprite->SetPosition(savedPosition, -1.0f);
}

// Only Spine animations are drawn mixed.
void TGAnimation::DrawMixed(float /*alpha*/, unsigned int /*color*/, const Std::vector<TGAnimation *> &/*overlays*/) {
}

void TGAnimation::DrawWithLightMap(float alpha, void *lightMap, int /*frame*/) {
	if (!_currentSprite)
		return;

	wxPoint savedPosition = _currentSprite->GetPosition();

	// (The original reads the size as an int although the field is a float: that read
	// fails and gives -1, which leaves the sprite's own scale alone. Reproduced.)
	float scale = (float)_state.GetInt(kAnimationSize);
	wxPoint position = GetCurrentSpritePosition();

	_currentSprite->SetPosition(position, scale);
	_currentSprite->DrawWithLightMap(alpha, 0xFFFFFF, lightMap);
	_currentSprite->SetPosition(savedPosition, -1.0f);
}

void TGAnimation::ContinueStoppedAnimation() {
	if (!_stopped)
		return;

	_stopped = false;
	traceAnimation("\"%s\" (active id: %d, data id: %d)", _state, _data);

	_timer.AdjustTimer(TGameControl::GetStopTime().GetTime());
	if (_timer.GetTime() < 0)
		_timer.SetTime();
}

bool TGAnimation::IsPreloaded() const {
	return _state.GetBool(kAnimationPreloaded);
}

void TGAnimation::SetStartedByUser(bool startedByUser) {
	_state.SetValue(kAnimationStartedByUser, startedByUser, TSendEventEnum::kNoEvent);
}

void TGAnimation::Load() {
	_timer.SetTime();
	_timer.AdjustTimer(-(long)_state.GetInt(kAnimationCalledTime));

	int index = _state.GetInt(kAnimationCurrentSpriteIndex);

	if (index == -1) {
		_state.SetValue(kAnimationCurrentSpriteIndex, 0, TSendEventEnum::kSendEvent);
		index = 0;
	}

	if (index < 0 || index >= (int)_sprites.size()) {
		_currentSprite = nullptr;
		_state.SetValue(kAnimationCurrentSpriteIndex, -1, TSendEventEnum::kNoEvent);
	} else {
		_currentSprite = _sprites[index];
	}

	// (the animations of type 0xF objects are not running after a load)
	if (_ownerObject.GetId()[3] == 0x0F)
		_state.SetValue(kAnimationActive, false, TSendEventEnum::kNoEvent);

	_stopped = false;
}

void TGAnimation::Save() {
	bool keep = IsPreloaded() || (_state.GetBool(kAnimationActive) && _state.GetBool(kAnimationStartedByUser));

	if (keep) {
		TTimer timer = _timer;

		if (_stopped)
			timer.AdjustTimer(TGameControl::GetStopTime().GetTime());
		_state.SetValue(kAnimationCalledTime, (int)timer.GetTime(), TSendEventEnum::kSendEvent);
		_state.SetTemporary(false);
	} else {
		_state.SetTemporary(true);
	}
}

void TGAnimation::ClearAnimations() {
	for (TGAnimation *animation : *RunningAnimations)
		delete animation;
	RunningAnimations->clear();
}

void TGAnimation::SaveAnimations() {
	for (TGAnimation *animation : *RunningAnimations)
		animation->Save();
}

// Every TSAnimation record of the game data (they are saved with the game) becomes a running animation again, as
// long as the animation it was made for still exists.
void TGAnimation::LoadAnimations() {
	ClearAnimations();

	TVList records;

	gameControl()->GetVisionaire()->GetList(kAnimationStateTable, records, false);
	for (TVisionaireObject *record : records) {
		TVisObjRef data(record->GetLink(kAnimationSavedObject));

		if (data.IsEmpty()) {
			if (tracing()) {
				TVisObjRef state(record);

				wxLog::logexpanded("Failed to load animation: \"%s\" (active id: %d). Could not find original "
				                   "animation.",
				                   state.GetName().mb_str(), PackVisId(state.GetId()));
			}
			continue;
		}

		TVisObjRef state(record);
		TGAnimation *animation = new THAnimation(state, data);

		animation->Load();
		RunningAnimations->push_back(animation);

		int parentType = data.GetParent().GetId()[3];

		if (graphics->GetPreloadedPicManager()->HasQueuedPictures())
			animation->PreloadSprites(parentType == 2 || parentType == 0x11);
		if (tracing())
			wxLog::logexpanded("Animation loaded: ");
	}
}

// The per-frame update.
void TGAnimation::ContinueAnimations() {
	for (TGAnimation *animation : *RunningAnimations) {
		if (animation->_stopped || animation->_paused)
			continue;
		if (!animation->_state.GetBool(kAnimationActive))
			continue;

		animation->SetCurrentSprite(false);
		if (animation->_state.GetBool(kAnimationActive))
			continue;

		if (animation->_state.GetBool(kAnimationPreloaded))
			animation->NotifyOwnersAnimationFinished();

		TVisObjRef action = animation->_data.GetLink(kAnimationAction);

		if (!action.IsEmpty())
			TGAction::AddRunningAction(action);

		if (!EventHandlerAnimStopped->IsEmpty())
			callEventHandler("AnimationStoppedHook", *EventHandlerAnimStopped, animation->_state);
	}

	auto it = RunningAnimations->begin();

	while (it != RunningAnimations->end()) {
		TGAnimation *animation = *it;

		if (!animation->_state.GetBool(kAnimationActive) && !animation->_state.GetBool(kAnimationPreloaded)) {
			it = RunningAnimations->erase(it);
			delete animation;
		} else {
			++it;
		}
	}
}

// Every animation but those of a menu scene (the scene that is the data object's grandparent) is stopped.
void TGAnimation::StopRunningAnimations() {
	if (tracing())
		wxLog::logexpanded("The following animations are stopped because changing from scene to a menu:");

	for (TGAnimation *animation : *RunningAnimations) {
		TVisObjRef scene = animation->_data.GetParent().GetParent();

		if (scene.GetId()[3] == 4 && scene.GetBool(kSceneIsMenu))
			continue;

		animation->_stopped = true;
		traceAnimation("\"%s\" (active id: %d, data id: %d)", animation->_state, animation->_data);
	}

	if (tracing())
		wxLog::logexpanded("--end of stopped animations---");
}

void TGAnimation::ContinueStoppedAnimations() {
	if (tracing())
		wxLog::logexpanded("The following animations are continued because changing from menu to a scene:");

	for (TGAnimation *animation : *RunningAnimations)
		animation->ContinueStoppedAnimation();

	if (tracing())
		wxLog::logexpanded("--end of continued animations---");
}

void TGAnimation::ReattachAnimations(TManagedObject &object) {
	for (TGAnimation *animation : *RunningAnimations) {
		if (!animation->_state.GetBool(kAnimationActive))
			continue;
		if (!(animation->_ownerObject == object.GetRef()))
			continue;
		if (Common::find(animation->_owners.begin(), animation->_owners.end(), &object) != animation->_owners.end())
			continue;

		animation->_owners.push_back(&object);
		object.SetAnimation(animation);
	}
}

TGAnimation *TGAnimation::StartAnimation(const TVisObjRef &dataObject, TAnimationOwner *owner, bool reverse,
                                         float scale, int frame) {
	if (dataObject.IsEmpty())
		return nullptr;

	Std::vector<TSprite> sprites;

	dataObject.GetSprites(kAnimationSprites, sprites);
	if (sprites.empty() && !TTAnimation::IsModelAnimation(dataObject) &&
	    !TTAnimation::IsBonesAnimation(dataObject)) {
		traceAnimation("Animation has no frames: \"%s\" (Id: %d)", dataObject);
		return nullptr;
	}

	auto found = findByData(*RunningAnimations, dataObject);

	if (found == RunningAnimations->end()) {
		// a new animation
		TVisObjRef state = gameControl()->GetVisionaire()->CreateActiveObject(kAnimationStateTable, dataObject);
		TGAnimation *animation = new THAnimation(state, dataObject);

		animation->Start(reverse, scale);

		int parentType = animation->_state.GetLink(kAnimationSavedObject).GetParent().GetId()[3];

		if (graphics->GetPreloadedPicManager()->HasQueuedPictures())
			animation->PreloadSprites(parentType == 2 || parentType == 0x11);
		animation->SetCurrentSprite(false);
		RunningAnimations->push_back(animation);
		traceAnimation("Animation added: \"%s\" (active id: %d, data id: %d)", animation->_state, dataObject);

		if (owner)
			animation->_owners.push_back(owner);
		return animation;
	}

	TGAnimation *animation = *found;

	if (animation->IsPreloaded()) {
		if (animation->_state.GetBool(kAnimationActive)) {
			traceAnimation("Preloaded animation is already running: \"%s\" (active id: %d, data id: %d)",
			               animation->_state, dataObject);
		} else {
			traceAnimation("Showing preloaded animation: \"%s\" (active id: %d, data id: %d)",
			               animation->_state, dataObject);
			animation->Start(reverse, scale);
			if (frame >= 0 && frame < animation->GetFrameCount())
				animation->_state.SetValue(kAnimationCurrentSpriteIndex, frame - 1, TSendEventEnum::kSendEvent);
			animation->SetCurrentSprite(true);
		}
	} else {
		// an animation that has ended and only waits to be deleted
		if (!animation->_state.GetBool(kAnimationActive))
			return nullptr;
		traceAnimation("Animation is already running: \"%s\" (active id: %d, data id: %d)",
		               animation->_state, dataObject);
	}

	if (owner && Common::find(animation->_owners.begin(), animation->_owners.end(), owner) == animation->_owners.end())
		animation->_owners.push_back(owner);
	return animation;
}

TGAnimation *TGAnimation::StartLuaAnimation(const TVisObjRef &dataObject, bool reverse, float scale) {
	if (dataObject.IsEmpty())
		return nullptr;

	Std::vector<TSprite> sprites;

	dataObject.GetSprites(kAnimationSprites, sprites);
	if (sprites.empty() && !TTAnimation::IsModelAnimation(dataObject) &&
	    !TTAnimation::IsBonesAnimation(dataObject)) {
		traceAnimation("Animation has no frames: \"%s\" (Id: %d)", dataObject);
		return nullptr;
	}

	TVisObjRef state = gameControl()->GetVisionaire()->CreateActiveObject(kAnimationStateTable, dataObject);
	TGAnimation *animation = new THAnimation(state, dataObject);

	animation->Start(reverse, scale);
	if (graphics->GetPreloadedPicManager()->HasQueuedPictures())
		animation->PreloadSprites(true);
	animation->SetCurrentSprite(false);
	RunningAnimations->push_back(animation);
	traceAnimation("Animation added: \"%s\" (active id: %d, data id: %d)", animation->_state, dataObject);
	return animation;
}

void TGAnimation::hideAnimation(Std::list<TGAnimation *>::iterator position, const TVisObjRef &dataObject) {
	TGAnimation *animation = *position;

	animation->_state.SetValue(kAnimationActive, false, TSendEventEnum::kNoEvent);

	if (!EventHandlerAnimStopped->IsEmpty())
		callEventHandler("AnimationStoppedHook", *EventHandlerAnimStopped, animation->_state);

	if (animation->_state.GetBool(kAnimationPreloaded)) {
		// a preloaded animation stays, ready to be shown again
		traceAnimation("Preloaded animation hidden: \"%s\" (Id: %d)", dataObject);
		animation->NotifyOwnersAnimationFinished();
	} else {
		traceAnimation("Animation removed: \"%s\" (active id: %d, data id: %d)", animation->_state, dataObject);
		delete animation;
		RunningAnimations->erase(position);
	}
}

void TGAnimation::HideAnimation(const TVisObjRef &dataObject) {
	auto found = findByData(*RunningAnimations, dataObject);

	if (found != RunningAnimations->end())
		hideAnimation(found, dataObject);
	else
		traceAnimation("Cannot hide animation \"%s\" (Id: %d) because it is not running.", dataObject);
}

// `owner` stops using the animation; it is hidden when nobody else does.
void TGAnimation::HideAnimation(TGAnimation *animation, TAnimationOwner *owner) {
	Std::list<TGAnimation *>::iterator found = RunningAnimations->begin();

	while (found != RunningAnimations->end() && !((*found)->_state == animation->_state))
		++found;

	if (found == RunningAnimations->end()) {
		traceAnimation("Cannot hide animation \"%s\" (id: %d) because it is not running.",
		               animation->GetDataObject());
		return;
	}

	Std::vector<TAnimationOwner *> &owners = animation->_owners;

	if (!owners.empty()) {
		auto ownerIt = Common::find(owners.begin(), owners.end(), owner);

		if (ownerIt != owners.end())
			owners.erase(ownerIt);
		if (!owners.empty()) {
			traceAnimation("Animation \"%s\" (id: %d) not hidden because there are still other owners of this "
			               "animation.",
			               animation->GetDataObject());
			return;
		}
	}

	hideAnimation(found, animation->GetDataObject());
}

void TGAnimation::HideAnimation(TGAnimation *animation, TManagedObject *owner) {
	HideAnimation(animation, static_cast<TAnimationOwner *>(owner));
}

// Only a preloaded animation can be unloaded; it is deleted even when it is running.
void TGAnimation::UnloadAnimation(const TVisObjRef &dataObject) {
	if (dataObject.IsEmpty())
		return;

	auto found = findByData(*RunningAnimations, dataObject);

	if (found == RunningAnimations->end()) {
		traceAnimation("Animation could not be unloaded because it is not preloaded: \"%s\" (id: %d)", dataObject);
		return;
	}

	TGAnimation *animation = *found;

	if (!animation->IsPreloaded())
		return;

	traceAnimation("Animation unloaded: \"%s\" (id: %d)", dataObject);
	delete animation;
	RunningAnimations->erase(found);
}

void TGAnimation::PreloadAnimation(const TVisObjRef &dataObject) {
	if (dataObject.IsEmpty())
		return;

	auto found = findByData(*RunningAnimations, dataObject);

	if (found != RunningAnimations->end()) {
		traceAnimation("Already existing animation preloaded: \"%s\" (Id: %d)", dataObject);
		(*found)->_state.SetValue(kAnimationPreloaded, true, TSendEventEnum::kNoEvent);
		return;
	}

	traceAnimation("Animation preloaded: \"%s\" (id: %d)", dataObject);

	TVisObjRef state = gameControl()->GetVisionaire()->CreateActiveObject(kAnimationStateTable, dataObject);
	TGAnimation *animation = new TGAnimation(state, dataObject);

	animation->_state.SetValue(kAnimationPreloaded, true, TSendEventEnum::kNoEvent);
	animation->_state.SetValue(kAnimationActive, false, TSendEventEnum::kNoEvent);
	graphics->GetPreloadedPicManager()->PreloadPictures(animation->_sprites);
	RunningAnimations->push_back(animation);
}

bool TGAnimation::AnimationIsRunning(const TVisObjRef &dataObject) {
	auto found = findByData(*RunningAnimations, dataObject);

	return found != RunningAnimations->end() && (*found)->_state.GetBool(kAnimationActive);
}

TGAnimation *TGAnimation::GetAnimationByObject(const TVisObjRef &state) {
	for (TGAnimation *animation : *RunningAnimations) {
		if (sameId(animation->_state, state))
			return animation;
	}
	return nullptr;
}

TGAnimation *TGAnimation::GetAnimation(const TVisObjRef &dataObject) {
	auto found = findByData(*RunningAnimations, dataObject);

	return (found != RunningAnimations->end()) ? *found : nullptr;
}

// The object is a scene; the animation is looked up in the animations of all its objects.
TVisObjRef TGAnimation::GetObjectAnimationByName(const TVisObjRef &object, const wxString &name) {
	TVList sceneObjects;
	TCharHolder wanted(name);

	object.GetLinks(kSceneObjects, TypeOrder::kValue0, sceneObjects);
	for (TVisionaireObject *sceneObject : sceneObjects) {
		TVList animations;

		sceneObject->GetLinks(kObjectAnimations, TypeOrder::kValue0, animations);
		for (TVisionaireObject *animation : animations) {
			if (animation->GetName().Cmp(wanted) == 0)
				return TVisObjRef(*animation);
		}
	}
	return TVisObjRef();
}

// The animation `subName` of the object `name`.
TVisObjRef TGAnimation::GetObjectAnimationByName(const TVisObjRef &object, const wxString &name,
                                                 const wxString &subName) {
	TVList sceneObjects;
	TCharHolder wantedObject(name);
	TCharHolder wantedAnimation(subName);

	object.GetLinks(kSceneObjects, TypeOrder::kValue0, sceneObjects);
	for (TVisionaireObject *sceneObject : sceneObjects) {
		if (sceneObject->GetName().Cmp(wantedObject) != 0)
			continue;

		TVList animations;

		sceneObject->GetLinks(kObjectAnimations, TypeOrder::kValue0, animations);
		for (TVisionaireObject *animation : animations) {
			if (animation->GetName().Cmp(wantedAnimation) == 0)
				return TVisObjRef(*animation);
		}
	}
	return TVisObjRef();
}

// The character's outfits' random, standing, talk and walk animations, in that order.
TVisObjRef TGAnimation::GetCharacterAnimationByName(TVisObjRef &character, wxString &name) {
	if (character.IsEmpty())
		return TVisObjRef();

	static const int kAnimationFields[] = {kOutfitRandomAnimations, kOutfitStandingAnimations,
	                                       kOutfitTalkAnimations, kOutfitWalkAnimations};
	TVList outfits;
	TCharHolder wanted(name);

	character.GetLinks(kCharacterOutfits, TypeOrder::kValue0, outfits);
	for (TVisionaireObject *outfitObject : outfits) {
		TVisObjRef outfit(*outfitObject);

		for (int field : kAnimationFields) {
			TVList animations;

			outfit.GetLinks(field, TypeOrder::kValue0, animations);
			for (TVisionaireObject *animation : animations) {
				if (animation->GetName().Cmp(wanted) == 0)
					return TVisObjRef(*animation);
			}
		}
	}
	return TVisObjRef();
}

TVisObjRef TGAnimation::GetAnimationByName(const wxString &name) {
	TCharHolder wanted(name);

	for (TGAnimation *animation : *RunningAnimations) {
		if (animation->_state.GetName().Cmp(wanted) == 0)
			return animation->_state;
	}
	return TVisObjRef();
}

TVisObjRef TGAnimation::GetAnimationById(int id) {
	for (TGAnimation *animation : *RunningAnimations) {
		if (PackVisId(animation->_data.GetId()) == id)
			return animation->_state;
	}
	return TVisObjRef();
}

void TGAnimation::GetAnimations(TVList &list) {
	list.clear();
	for (TGAnimation *animation : *RunningAnimations)
		list.push_back(animation->_state);
}

void TGAnimation::RegisterEventHandlerAnimStarted(const wxString &handler) {
	*EventHandlerAnimStarted = handler;
}

void TGAnimation::RegisterEventHandlerAnimStopped(const wxString &handler) {
	*EventHandlerAnimStopped = handler;
}

wxString TGAnimation::GetEventHandlerAnimStarted() {
	return *EventHandlerAnimStarted;
}

wxString TGAnimation::GetEventHandlerAnimStopped() {
	return *EventHandlerAnimStopped;
}

unsigned long TGAnimation::GetAnimationCount() {
	return RunningAnimations->size();
}

long TGAnimation::GetSizeOfAllAnimations() {
	long size = 0;

	for (TGAnimation *animation : *RunningAnimations) {
		for (TPictureIO *sprite : animation->_sprites)
			size += (int)sprite->GetSpriteMemSize();
	}
	return size;
}

Std::list<TGAnimation *> &TGAnimation::GetRunningAnimations() {
	return *RunningAnimations;
}

namespace {

wxString formatText(const char *format, ...) {
	va_list args;

	va_start(args, format);
	const Common::String text = Common::String::vformat(format, args);
	va_end(args);

	return wxString(text);
}

const char *trueFalse(bool value) {
	return value ? "true" : "f";
}

}

// The lines the debugger shows for a running animation: its names and ids, the sprite and the loop, who owns it,
// its state, the memory its pictures take, and what kind of animation it is.
void TGAnimation::GetAnimationDetails(Std::list<TGAnimation *>::iterator position, Std::list<wxString> &lines) {
	TGAnimation *animation = *position;
	TVisObjRef dataObject = animation->GetDataObject();
	TVisObjRef owner = dataObject.GetParent();
	wxString name = wxString(animation->_state.GetName());

	lines.push_back(formatText("Animation \"%s\" (active id: %d, data id: %d)", name.mb_str().c_str(),
	                           PackVisId(animation->_state.GetId()), PackVisId(animation->_data.GetId())));

	wxString text;
	const int spriteIndex = animation->_state.GetInt(kAnimationCurrentSpriteIndex);

	if (spriteIndex >= 0)
		text = formatText("Sprite-index: %d/%d, ", spriteIndex + 1, (int)animation->_sprites.size());
	else
		text = wxString("Sprite-index: invalid, ");

	const int loopsDone = animation->_state.GetInt(kAnimationLoops);
	const int loops = animation->GetDataObject().GetInt(kAnimationNumberOfLoops);

	if (loops == 0)
		text += wxString("endless loop");
	else
		text += formatText("loop: %d/%d", loops - loopsDone + 1, loops);
	lines.push_back(text);

	for (TAnimationOwner *animationOwner : animation->_owners) {
		text = wxString("Owner: ") + animationOwner->GetOwnerName();

		TId id = animationOwner->GetOwnerId();

		if (id.getId() != -1) {
			const wxString &table = gameControl()->GetVisionaire()->GetTableNamePlural(id.getTable(), true);

			text += formatText(" (id: %d, table: %s)", id.getId(), table.mb_str().c_str());
		}
		lines.push_back(text);
	}

	lines.push_back(formatText("active: %s, stopped: %s, preloaded: %s", trueFalse(animation->_state.GetBool(kAnimationActive)),
	                           trueFalse(animation->_stopped), trueFalse(animation->_state.GetBool(kAnimationPreloaded))));

	long size = 0;

	for (TPictureIO *sprite : animation->_sprites)
		size += (int)sprite->GetSpriteMemSize();

	text = wxString("Animation size in graphics memory: ");
	if (size > 9999999)
		text += formatText("%d MB", (int)(size >> 20));
	else if (size > 9999)
		text += formatText("%d KB", (int)(size >> 10));
	else
		text += formatText("%d bytes", (int)size);
	lines.push_back(text);

	text = wxString("Animation type: ");

	const int table = owner.GetId()[3];

	if (table == 6) {
		text += wxString(owner.GetBool(kObjectIsItem) ? "item animation" : "object animation");
	} else if (table == 0x11) {
		switch (animation->GetDataObject().GetParentField()) {
		case 0x10B:
			text += wxString("walk animation");
			break;
		case 0x10C:
			text += wxString("talk animation");
			break;
		case 0x141:
			text += wxString("random animation");
			break;
		case 0x17F:
			text += wxString("standing animation");
			break;
		case 0x10D:
			text += wxString("character animation");
			break;
		default:
			text += wxString("undefined outfit animation");
			break;
		}
	} else if (table == 0xF) {
		text += wxString("cursor animation");
	} else if (table == 2) {
		text += wxString("button animation");
	} else {
		text += wxString("unknown");
	}
	lines.push_back(text);
}

// The details of every running animation, a blank line after each (with `onlyPreloaded` only the preloaded ones
// that are not cursors).
void TGAnimation::PrintRunningAnimations(Std::list<wxString> &lines, bool onlyPreloaded) {
	if (RunningAnimations->empty()) {
		lines.push_back(wxString("No Animations Running"));
		return;
	}

	lines.push_back(wxString("Running Animations:"));

	for (Std::list<TGAnimation *>::iterator it = RunningAnimations->begin(); it != RunningAnimations->end(); ++it) {
		if (onlyPreloaded) {
			TVisObjRef owner = (*it)->GetDataObject().GetParent();
			bool preloaded = owner.GetId()[3] == 0xF ? false : (*it)->_state.GetBool(kAnimationPreloaded);

			if (!preloaded)
				continue;
		}

		GetAnimationDetails(it, lines);
		lines.push_back(wxString(""));
	}
}

// The running animation number `index` in a frame of 256 by 256 pixels at `position` (the sprite shown now, or
// with `drawFirstSprite` the first when it shows none), its details go to `lines`; `position` moves down by a
// frame.
void TGAnimation::DrawAnimation(int index, wxPoint &position, unsigned int color, float alpha, Std::list<wxString> &lines,
                                bool drawFirstSprite) {
	if (index < 0 || index >= (int)RunningAnimations->size()) {
		lines.push_back(wxString("Invalid Animation"));
		return;
	}

	wxRect rect;

	rect.SetLeft(position.x);
	rect.SetTop(position.y);
	rect.SetWidth(0x100);
	rect.SetHeight(0x100);

	wxRect frame = rect;

	frame.SetLeft(rect.x - 1);
	frame.SetTop(rect.y - 1);
	frame.SetRight(rect.GetRight() + 1);
	frame.SetBottom(rect.GetBottom() + 1);
	graphics->DrawBox(frame, color, alpha);

	Std::list<TGAnimation *>::iterator it = RunningAnimations->begin();

	for (int i = 0; i < index; i++)
		++it;

	TGAnimation *animation = *it;
	TPictureIO *sprite = nullptr;

	if (animation->_state.GetBool(kAnimationActive) && animation->IsSpriteIndexValid())
		sprite = animation->_sprites[animation->_state.GetInt(kAnimationCurrentSpriteIndex)];
	else if (drawFirstSprite && !animation->_sprites.empty())
		sprite = animation->_sprites.front();

	if (sprite) {
		if (sprite->GetWidth() <= 0xFF)
			rect.SetWidth(sprite->GetWidth());
		if (sprite->GetHeight() <= 0xFF)
			rect.SetHeight(sprite->GetHeight());

		sprite->DrawWithDestRect(rect, 1.0f, 0xFFFFFFFF);
	}

	GetAnimationDetails(it, lines);
	position.y += 0x100;
}

void TGAnimation::initStatics() {
	TGAnimation::EventHandlerAnimStarted = new wxString();
	TGAnimation::EventHandlerAnimStopped = new wxString();
	TGAnimation::RunningAnimations = new Std::list<TGAnimation *>();
}

void TGAnimation::deinitStatics() {
	delete TGAnimation::RunningAnimations;
	TGAnimation::RunningAnimations = nullptr;
	delete TGAnimation::EventHandlerAnimStopped;
	TGAnimation::EventHandlerAnimStopped = nullptr;
	delete TGAnimation::EventHandlerAnimStarted;
	TGAnimation::EventHandlerAnimStarted = nullptr;
}

} // End of namespace Visionnaire
