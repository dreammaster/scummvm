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

#include "visionnaire/visionnaire.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/records.h"

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_button.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// The names a new action gets by where it hangs.
wxString *TTAction::strAction = nullptr;
wxString *TTAction::strRightClickAction = nullptr;
wxString *TTAction::strStartAction = nullptr;

void TTAction::OnCreate(TVisionaireObject *object) {
	TVisionaireObject *parent = object->GetParent();
	if (!parent)
		return;

	if (parent->GetTId().getTable() == 0)
		object->SetName(TCharHolder(*strAction));
	if (object->GetParentField() == kGameRightClickAction)
		object->SetName(TCharHolder(*strRightClickAction));
	if (object->GetParentField() == kGameStartAction)
		object->SetName(TCharHolder(*strStartAction));
	if (parent->GetTId().getTable() == 6)
		object->SetValue(kActionExecutionType, 6, TSendEventEnum::kNoEvent);
}

// An area action starts with a new action (of execution type 0x1D) and an "any" character.
void TTAreaAction::OnCreate(TVisionaireObject *object) {
	TVisObjRef parent(object);
	TVisObjRef action = object->GetVisionaire()->CreateObject(7, parent, kAreaActionAction);

	action.SetValue(kActionExecutionType, 0x1D, TSendEventEnum::kNoEvent);
	object->SetLinkAnyObject(kAreaActionCharacter, false);
}

// A new character gets a name text, a first outfit (its current one) and default scale/dialog values.
void TTCharacter::OnCreate(TVisionaireObject *object) {
	TVisObjRef self(object);

	object->GetVisionaire()->CreateObject(14, self, kCharacterName);
	TVisObjRef outfit = object->GetVisionaire()->CreateObject(17, self, kCharacterOutfits);
	self.SetLink(kCharacterCurrentOutfit, outfit, true);

	object->SetValue(kCharacterScale, true, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterScaleFactor, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterDialogVerticalSpace, 10, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterActionDestPosition, wxPoint{-1, -1}, TSendEventEnum::kNoEvent);
}

// The defaults of a new game object - the loading record, the language, the first interface classes, the sizes
// of the picture buffers and a random game id.
void TTGame::OnCreate(TVisionaireObject *object) {
	TVisObjRef game(object);
	TVisionaire *visionaire = object->GetVisionaire();

	visionaire->CreateObject(21, game, kGameLoading);
	object->SetValue(kGameFadeDelay, 600, TSendEventEnum::kNoEvent);
	object->SetValue(kGameFadeEffect, 3, TSendEventEnum::kNoEvent);
	object->SetValue(kGameWindowResolution, wxPoint{640, 480}, TSendEventEnum::kNoEvent);
	object->SetValue(kGameScrollSpeed, 300, TSendEventEnum::kNoEvent);
	object->SetValue(kGameHoldTime, 600, TSendEventEnum::kNoEvent);
	object->SetValue(kGameMinificationFilter, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameMagnificationFilter, 0, TSendEventEnum::kNoEvent);
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kGameLeftClickBehaviour, 1, TSendEventEnum::kNoEvent);   // (engine 5.3)
	}
	object->SetValue(kGameLeftHoldBehaviour, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameMiddleClickBehaviour, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameRightClickBehaviour, 0, TSendEventEnum::kNoEvent);

	TVisObjRef language = visionaire->CreateObject(18, game, kGameLanguages);

	object->SetLink(kGameStandardLanguage, language.GetObjectPointer()->GetTId(), false);
	object->SetValue(kGameCommandBehaviour, 2, TSendEventEnum::kNoEvent);
	object->SetValue(kGameAlwaysAllowSkipText, false, TSendEventEnum::kNoEvent);
	object->SetValue(kGameDrawActionText, 1, TSendEventEnum::kNoEvent);
	object->SetValue(kGameSceneComposedFiles, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameCharacterComposedFiles, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameInterfaceComposedFiles, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameGameComposedFiles, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameMovieComposedFiles, 2, TSendEventEnum::kNoEvent);
	object->SetValue(kGameSpeakerTextAlignment, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameTextAlignment, 2, TSendEventEnum::kNoEvent);
	object->SetValue(kGameKeepCharacterSpritesDuringMenus, true, TSendEventEnum::kNoEvent);
	object->SetValue(kGameDisableInteractionDuringAnim, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameAutoHideInterfacesInMenu, true, TSendEventEnum::kNoEvent);

	static const char *const kInterfaceClassNames[] = {
		"MainInterface", "Inventory", "SecondaryInterface", "OptionsInterface", "Miscellaneous"
	};

	for (const char *name : kInterfaceClassNames) {
		TVisObjRef interfaceClass = visionaire->CreateObject(31, game, kGameInterfaceClasses);

		interfaceClass.SetValue(kInterfaceClassName, wxString(name), TSendEventEnum::kSendEvent);
	}

	object->SetValue(kGamePictureCacheSize, 40, TSendEventEnum::kNoEvent);
	object->SetValue(kGameCursorHorizontalScrollDistance, 5, TSendEventEnum::kNoEvent);
	object->SetValue(kGameCursorVerticalScrollDistance, 5, TSendEventEnum::kNoEvent);
	object->SetValue(kGamePreloadPicThreads, 3, TSendEventEnum::kNoEvent);
	object->SetValue(kGamePreloadedPicBufferSize, 0x4000, TSendEventEnum::kNoEvent);
	object->SetValue(kGamePicBufferSize, 0x1D4C0, TSendEventEnum::kNoEvent);
	object->SetValue(kSpeakerSoundPanFactor, 8, TSendEventEnum::kNoEvent);
	object->SetValue(kGameExecuteCalledActionImmediately, true, TSendEventEnum::kNoEvent);

	// the id of the game is a random number
	int identifier = g_engine->getRandomNumber(0x7FFFFFFE);

	object->SetValue(kGameId, CONVTOSTR(identifier), TSendEventEnum::kNoEvent);

	// (engine 5.3) the smallest turn of a character, in degrees (standing and walking), and no limit of the frame rate
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kGameMinimumTurnAngle, 30, TSendEventEnum::kSendEvent);
		object->SetValue(kGameMinimumWalkTurnAngle, 60, TSendEventEnum::kSendEvent);
		object->SetValue(kGameLimitFramerate, 0, TSendEventEnum::kSendEvent);
	}
}

// A new interface moves by one, scrolls its items by one and is visible, and takes the first interface class of
// the game.
void TTInterface::OnCreate(TVisionaireObject *object) {
	object->SetValue(kInterfaceDisplacement, 1, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceScrollStepSize, 1, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceDisplacement, 1, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceVisible, true, TSendEventEnum::kNoEvent);

	TVList classes;

	object->GetVisionaire()->GetGame().GetLinks(kGameInterfaceClasses, TypeOrder::kValue1, classes);
	if (!classes.empty())
		object->SetLink(kInterfaceInterfaceClass, classes.front()->GetTId(), false);
}

// A new outfit walks and stands in the four directions (front, back, left, right), and has the defaults of the
// 3D model shown with it and of the random animations.
void TTOutfit::OnCreate(TVisionaireObject *object) {
	TVisObjRef outfit(object);
	TVisionaire *visionaire = object->GetVisionaire();

	object->SetValue(kOutfitCharacterSpeed, 350, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitSlideWalkAnimation, true, TSendEventEnum::kSendEvent);

	static const struct {
		int direction;
		const char *name;
	} kDirections[] = {
		{270, "front"}, {90, "back"}, {180, "left"}, {0, "right"}
	};
	static const int kLists[] = {kOutfitWalkAnimations, kOutfitStandingAnimations};

	for (int list : kLists) {
		for (const auto &direction : kDirections) {
			TVisObjRef animation = visionaire->CreateObject(9, outfit, list);

			animation.SetValue(kAnimationDirection, direction.direction, TSendEventEnum::kSendEvent);
			animation.SetName(TCharHolder(direction.name));
		}
	}

	object->SetValue(kOutfitCameraHeight, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitCameraAngle, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitLightPosX, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitLightPosY, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitLightPosZ, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitLightColor, 0x8E9999, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelScaleFactor, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelShadowVisibility, 50, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelShadow, 2, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelUseToonShading, false, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelToonNuances, 3, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelShowOutline, false, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelOutlineColor, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelOutlineWidth, 5, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitAmbientLightColor, 0x667F7F, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitModelAmbientOcclusion, 50, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitRandomMinTime, 10000, TSendEventEnum::kSendEvent);
	object->SetValue(kOutfitRandomMaxTime, 30000, TSendEventEnum::kSendEvent);
	// The turn speed of a model character (the upgrade of old data gives 100 too)
	if (g_engineVersion >= EngineVersion::k503) {
		object->SetValue(kOutfitModelTurnSpeed, 100, TSendEventEnum::kSendEvent);
	}
}

// The defaults of a new particle system of the editor.
void TTParticles::OnCreate(TVisionaireObject *object) {
	// (5.0.1 and before set none of these)
	if (g_engineVersion < EngineVersion::k503)
		return;

	const Std::vector<float> zeros(100, 0.0f);
	const Std::vector<float> ones(100, 1.0f);
	Std::vector<int> controls(100, 0);

	controls[0] = 1;
	controls[99] = 1;

	object->SetValue(kParticleTexture, TCharHolder(), TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaterialMode, 2, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleTilesX, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleTilesY, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleType, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticlePosX, 200, TSendEventEnum::kSendEvent);
	object->SetValue(kParticlePosY, 200, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleEmitterType, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleEmitterSizeX, 200, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleEmitterSizeY, 200, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleEmitterSizeZ, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaxParticles, 250, TSendEventEnum::kSendEvent);
	object->SetValue(kParticlePerTime, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticlePhiX, 22, TSendEventEnum::kSendEvent);
	object->SetValue(kParticlePhiY, 22, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMinSize, 0.0299999993f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaxSize, 0.300000012f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMinVelocity, 0.00999999978f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaxVelocity, 0.0199999996f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMinLife, 60, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaxLife, 60, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMinColor, 8355711, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleMaxColor, 16777215, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleRotationX, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleRotationZ, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleActiveStages, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColor0, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColor1, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColor2, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColor3, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColorCurve0, zeros, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColorCurve1, zeros, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColorCurve2, zeros, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendColorCurve3, zeros, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleColorControlPoints0, controls, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleColorControlPoints1, controls, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleColorControlPoints2, controls, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleColorControlPoints3, controls, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceType, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceStrength, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceRotationX, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceRotationZ, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceXPos, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceYPos, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceZPos, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleForceBlend, 0.999000013f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendSizeCurve, ones, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleSizeControlPoints, controls, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendMaxTile, -1, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendTilesCurve, zeros, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleBlendTilesControlPoints, controls, TSendEventEnum::kSendEvent);
}

wxString TTActionPart::GetNameInList(const TVisionaireObject *object) {
	return wxString(object->GetName());
}

wxString TTText::GetNameInList(const TVisionaireObject *object) {
	return wxString(object->GetName());
}

void TTAction::initStatics() {
	TTAction::strAction = new wxString("Action");
	TTAction::strRightClickAction = new wxString("Action");
	TTAction::strStartAction = new wxString("Action");
}

void TTAction::deinitStatics() {
	delete TTAction::strStartAction;
	TTAction::strStartAction = nullptr;
	delete TTAction::strRightClickAction;
	TTAction::strRightClickAction = nullptr;
	delete TTAction::strAction;
	TTAction::strAction = nullptr;
}

} // End of namespace Visionnaire
