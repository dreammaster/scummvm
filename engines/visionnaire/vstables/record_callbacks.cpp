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

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/records.h"

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/ts_text.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_button.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

void TSAction::OnCreate(TVisionaireObject *object) {
	object->SetValue(kActionActionPartIndex, -1, TSendEventEnum::kNoEvent);
	object->SetValue(kActionContinueWaitForEndIfElse, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kActionTimerStarted, false, TSendEventEnum::kNoEvent);
	object->SetValue(kActionActionPartStarted, false, TSendEventEnum::kNoEvent);
}

void TSAction::OnInit(TVisionaireObject *object) {
}

void TSAnimation::OnCreate(TVisionaireObject *object) {
	object->SetValue(kPlayOppositeDirection, false, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationCurrentSpriteIndex, -1, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationPreloaded, false, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationActive, false, TSendEventEnum::kNoEvent);
	object->SetValue(kFrameCount, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationSize, -1.0f, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationWaitingTime, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationStartedByUser, false, TSendEventEnum::kNoEvent);
}

void TSAnimation::OnInit(TVisionaireObject *object) {
}

// A new active text is not active.
void TSText::OnCreate(TVisionaireObject *object) {
	object->SetValue(kTextActive, false, TSendEventEnum::kNoEvent);
}

void TSText::OnInit(TVisionaireObject *object) {
}

void TTAction::OnInit(TVisionaireObject *object) {
}

void TTActionArea::OnCreate(TVisionaireObject *object) {
}

void TTActionArea::OnInit(TVisionaireObject *object) {
}

void TTActionPart::OnCreate(TVisionaireObject *object) {
	object->SetValue(kActionPartCommand, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kActionPartAltInt, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kActionPartAltInt2, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kActionPartInt, 0, TSendEventEnum::kNoEvent);
}

void TTActionPart::OnInit(TVisionaireObject *object) {
}

void TTAnimation::OnCreate(TVisionaireObject *object) {
	object->SetValue(kAnimationPosition, wxPoint{0, 0}, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationPause, 20, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationNumberOfLoops, 1, TSendEventEnum::kNoEvent);
	object->SetValue(kAnimationReplay, 0, TSendEventEnum::kNoEvent);
}

void TTAnimation::OnInit(TVisionaireObject *object) {
}

void TTAnimationFrame::OnCreate(TVisionaireObject *object) {
	object->SetValue(kAnimationFrameSoundVolume, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kAnimationFrameSoundBalance, 0, TSendEventEnum::kSendEvent);
}

void TTAnimationFrame::OnInit(TVisionaireObject *object) {
}

void TTAreaAction::OnInit(TVisionaireObject *object) {
}

void TTAudioBus::OnCreate(TVisionaireObject *object) {
}

void TTAudioBus::OnInit(TVisionaireObject *object) {
}

void TTButton::OnCreate(TVisionaireObject *object) {
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kButtonName);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kButtonConjunction);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(13, parent, kButtonActiveSprite);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(13, parent, kButtonInactiveSprite);
	}
	// (Night of the Rabbit: 4, where Deponia 1 has 3; what the new value stands for is not known)
	object->SetValue(kButtonType, g_engineVersion >= EngineVersion::k503 ? 4 : 3, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonCommandType, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonUse, 2, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonDraggable, false, TSendEventEnum::kSendEvent);
}

void TTButton::OnInit(TVisionaireObject *object) {
	object->SetValue(kButtonRotation, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonRotationCenter, wxPoint{-1, -1}, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonShaderSet, -1, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonScale, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonScaleX, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonScaleY, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kButtonMatrixId, 1, TSendEventEnum::kSendEvent);
	// The new visibility of a button, in percent
	if (g_engineVersion >= EngineVersion::k503) {
		object->SetValue(g_engineVersion >= EngineVersion::k53 ? kButtonVisibility : kButtonVisibility503, 100,
		                 TSendEventEnum::kSendEvent);
	}
	// And an offset of the button
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kButtonOffset, wxPoint{0, 0}, TSendEventEnum::kSendEvent);
	}
}

void TTCharacter::OnInit(TVisionaireObject *object) {
	object->SetValue(kCharacterActive, true, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterAnimIndex, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterVisibility, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterDestVisibility, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterTimeToDestVisibility, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterDirection, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterFollowReachDistance, -1, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterTint, -1, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterSize, 100.0f, TSendEventEnum::kNoEvent);
	object->SetValue(kCharacterMatrixId, 1, TSendEventEnum::kSendEvent);
	object->SetValue(kCharacterShaderSet, -1, TSendEventEnum::kSendEvent);
	object->SetValue(kCharacterLightmapActive, true, TSendEventEnum::kSendEvent);
}

void TTCommentSet::OnCreate(TVisionaireObject *object) {
}

void TTCommentSet::OnInit(TVisionaireObject *object) {
}

void TTCommentSetEntry::OnCreate(TVisionaireObject *object) {
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kCommentSetEntryText);
	}
}

void TTCommentSetEntry::OnInit(TVisionaireObject *object) {
}

void TTCondition::OnCreate(TVisionaireObject *object) {
	object->SetValue(kConditionIsVariable, true, TSendEventEnum::kSendEvent);
	object->SetValue(kConditionOperator, 0, TSendEventEnum::kSendEvent);
}

void TTCondition::OnInit(TVisionaireObject *object) {
}

void TTCursor::OnCreate(TVisionaireObject *object) {
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(9, parent, kCursorActiveAnimation);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(9, parent, kCursorInactiveAnimation);
	}
}

void TTCursor::OnInit(TVisionaireObject *object) {
}

void TTDialog::OnCreate(TVisionaireObject *object) {
}

void TTDialog::OnInit(TVisionaireObject *object) {
}

void TTDialogPart::OnCreate(TVisionaireObject *object) {
	object->SetValue(kDialogPartReturn, 0, TSendEventEnum::kSendEvent);
	// The operator of the value condition
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kDialogPartValueOperator, 0, TSendEventEnum::kSendEvent);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kDialogPartText);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kDialogPartAnswerText);
	}
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kDialogPartAltText);
	}
}

void TTDialogPart::OnInit(TVisionaireObject *object) {
	object->SetValue(kDialogPartAvailable, true, TSendEventEnum::kNoEvent);
}

// The position (counted from 1) of each dialog part on the way up, as "n.", the outermost first, a space, and
// the text of the part - when it is longer than 80 characters, its first 77 and "...".
wxString TTDialogPart::GenerateName() const {
	Common::U32String name;
	TVisObjRef child(*this);
	TVisObjRef parent = GetParent();

	while (!parent.IsEmpty()) {
		const int table = parent.GetId()[3];

		if (table != 11 && table != 12)
			break;

		if (table == 12) {
			child = parent;
		} else {
			TVList parts;
			int position = 0;

			parent.GetLinks(kDialogDialogParts, TypeOrder::kValue1, parts);

			for (TVisionaireObject *part : parts) {
				position++;

				if (TVisObjRef(part) == child) {
					name = Common::U32String(Common::String::format("%d.", position)) + name;
					break;
				}
			}
		}

		parent = parent.GetParent();
	}

	name += ' ';

	TTText text(GetLink(kDialogPartText));

	if (!text.IsEmpty()) {
		Common::U32String line = text.GetTextString().ToU32String();

		if (line.size() > 0x50)
			line = line.substr(0, 0x4D) + Common::U32String("...");

		name += line;
	}

	return wxString(name);
}

void TTEvent::OnCreate(TVisionaireObject *object) {
}

void TTEvent::OnInit(TVisionaireObject *object) {
}

void TTFont::OnCreate(TVisionaireObject *object) {
	object->SetValue(kFontTrueTypeFont, false, TSendEventEnum::kSendEvent);
	object->SetValue(kFontSize, 12.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kFontColor, 16777215, TSendEventEnum::kSendEvent);
	object->SetValue(kFontBorder, true, TSendEventEnum::kSendEvent);
	object->SetValue(kFontBorderColor, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kFontBorderSize, 2.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kFontShadow, true, TSendEventEnum::kSendEvent);
	object->SetValue(kFontShadowOffset, wxPoint{1, 1}, TSendEventEnum::kSendEvent);
	object->SetValue(kFontAlphabet, wxString("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"), TSendEventEnum::kSendEvent);
	object->SetValue(kFontLetterSpacing, -4, TSendEventEnum::kSendEvent);
	object->SetValue(kVerticalLetterSpacing, 3, TSendEventEnum::kSendEvent);
	object->SetValue(kFontSpaceWidth, 10, TSendEventEnum::kSendEvent);
	object->SetValue(kFontAutoLineBreak, false, TSendEventEnum::kSendEvent);
	object->SetValue(kFontLineWidth, 100, TSendEventEnum::kSendEvent);
}

void TTFont::OnInit(TVisionaireObject *object) {
}

void TTGame::OnInit(TVisionaireObject *object) {
	object->SetValue(kGameTextOutput, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameObjectTextOutput, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kGameHideCursor, false, TSendEventEnum::kNoEvent);
	object->SetValue(kGameHideInterfaces, false, TSendEventEnum::kNoEvent);
	object->SetValue(kGameQuake, false, TSendEventEnum::kNoEvent);
	object->SetValue(kGameTextSpeed, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kGameVideoSubtitlePosition, wxPoint{-1, -1}, TSendEventEnum::kNoEvent);
	object->SetValue(kGameShaderExclude, 0, TSendEventEnum::kNoEvent);
	// The layer over the picture (FadeOverlay) starts with no visibility and the color 0; without them the unset
	// values of an int are -1 (a layer that is drawn)
	if (g_engineVersion >= EngineVersion::k503) {
		object->SetValue(kGameOverlayVisibility, 0, TSendEventEnum::kNoEvent);
		object->SetValue(kGameOverlayColor, 0, TSendEventEnum::kNoEvent);
	}
	// The centers of the fades (-1: the middle of the picture)
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kGameFadeInCenter, wxPoint{-1, -1}, TSendEventEnum::kSendEvent);
	}
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kGameFadeCenter, wxPoint{-1, -1}, TSendEventEnum::kSendEvent);
	}
}

void TTInterface::OnInit(TVisionaireObject *object) {
	object->SetValue(kInterfaceVisible, true, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceVisibility, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceDestVisibility, 100, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceTimeToDestVisibility, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceItemsScrollPosition, 0, TSendEventEnum::kNoEvent);
	object->SetValue(kInterfaceMatrixId, 1, TSendEventEnum::kSendEvent);
	// The scale and the center of rotation of an interface (the fields are gone in 5.3)
	if (g_engineVersion == EngineVersion::k503) {
		object->SetValue(kInterfaceScale503, 1.0f, TSendEventEnum::kSendEvent);
		object->SetValue(kInterfaceRotationCenter503, wxPoint{0, 0}, TSendEventEnum::kSendEvent);
	}
}

void TTInterfaceClass::OnCreate(TVisionaireObject *object) {
}

void TTInterfaceClass::OnInit(TVisionaireObject *object) {
}

void TTLanguage::OnCreate(TVisionaireObject *object) {
}

void TTLanguage::OnInit(TVisionaireObject *object) {
}

void TTLoading::OnCreate(TVisionaireObject *object) {
}

void TTLoading::OnInit(TVisionaireObject *object) {
}

void TTModel::OnCreate(TVisionaireObject *object) {
}

void TTModel::OnInit(TVisionaireObject *object) {
}

void TTObject::OnCreate(TVisionaireObject *object) {
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kObjectName);
	}
	object->SetValue(kObjectScrollFactorX, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectScrollFactorY, 100, TSendEventEnum::kSendEvent);
	// The operator and the integer of the value condition
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kObjectValueOperator, 0, TSendEventEnum::kSendEvent);
	}
	if (g_engineVersion >= EngineVersion::k53) {
		object->SetValue(kObjectValueInt, 0, TSendEventEnum::kSendEvent);
	}
}

void TTObject::OnInit(TVisionaireObject *object) {
	object->SetValue(kObjectVisibility, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectDestVisibility, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectOffset, wxPoint{0, 0}, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectRotation, 0.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectRotationCenter, wxPoint{-1, -1}, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectShaderSet, -1, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectScale, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectScaleX, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectScaleY, 1.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kObjectMatrixId, 1, TSendEventEnum::kSendEvent);
}

void TTOutfit::OnInit(TVisionaireObject *object) {
}

void TTParticleContainer::OnCreate(TVisionaireObject *object) {
	object->SetValue(kParticleContainerLeadTime, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleContainerCameraZPosition, -3.0f, TSendEventEnum::kSendEvent);
	object->SetValue(kParticleContainerCameraZoom, 0.6666667f, TSendEventEnum::kSendEvent);
}

void TTParticleContainer::OnInit(TVisionaireObject *object) {
}

void TTParticles::OnInit(TVisionaireObject *object) {
}

void TTPoint::OnCreate(TVisionaireObject *object) {
}

void TTPoint::OnInit(TVisionaireObject *object) {
}

void TTScene::OnCreate(TVisionaireObject *object) {
	{
		TVisObjRef parent(object);
		object->GetVisionaire()->CreateObject(14, parent, kSceneName);
	}
	object->SetValue(kSceneScrollOnEdges, false, TSendEventEnum::kSendEvent);
	object->SetValue(kSceneMusicVolume, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kSceneMusicBalance, 0, TSendEventEnum::kSendEvent);
	object->SetValue(kSceneSavegameScrollStep, 1, TSendEventEnum::kSendEvent);
}

void TTScene::OnInit(TVisionaireObject *object) {
	object->SetValue(kSceneBrightness, 100, TSendEventEnum::kSendEvent);
	object->SetValue(kSceneShaderSet, -1, TSendEventEnum::kSendEvent);
}

void TTScript::OnCreate(TVisionaireObject *object) {
	object->SetValue(kScriptType, 1, TSendEventEnum::kSendEvent);
}

void TTScript::OnInit(TVisionaireObject *object) {
}

void TTScriptVariable::OnCreate(TVisionaireObject *object) {
}

void TTScriptVariable::OnInit(TVisionaireObject *object) {
}

void TTShader::OnCreate(TVisionaireObject *object) {
	object->SetValue(kShaderFS, wxString("?"), TSendEventEnum::kNoEvent);
	object->SetValue(kShaderVS, wxString("?"), TSendEventEnum::kNoEvent);
}

void TTShader::OnInit(TVisionaireObject *object) {
}

void TTPlugin::OnCreate(TVisionaireObject *object) {
}

void TTPlugin::OnInit(TVisionaireObject *object) {
}

// A new block is active and of type 0
void TTBlock::OnCreate(TVisionaireObject *object) {
	object->SetValue(kBlockActive, true, TSendEventEnum::kSendEvent);
	object->SetValue(kBlockType, 0, TSendEventEnum::kSendEvent);
}

void TTBlock::OnInit(TVisionaireObject *object) {
}

void TTBlockContainer::OnCreate(TVisionaireObject *object) {
}

// The types of a new component and curve are 0; nothing is done when they are initialized.
void TTComponent::OnCreate(TVisionaireObject *object) {
	object->SetValue(kComponentType, 0, TSendEventEnum::kSendEvent);
}

void TTComponent::OnInit(TVisionaireObject *object) {
}

void TTCurve::OnCreate(TVisionaireObject *object) {
	object->SetValue(kCurveType, 0, TSendEventEnum::kSendEvent);
}

void TTCurve::OnInit(TVisionaireObject *object) {
}

void TTBlockContainer::OnInit(TVisionaireObject *object) {
}

void TTSprite::OnCreate(TVisionaireObject *object) {
}

void TTSprite::OnInit(TVisionaireObject *object) {
}

void TTText::OnCreate(TVisionaireObject *object) {
}

void TTText::OnInit(TVisionaireObject *object) {
}

void TTTextLanguage::OnCreate(TVisionaireObject *object) {
}

void TTTextLanguage::OnInit(TVisionaireObject *object) {
}

void TTValue::OnCreate(TVisionaireObject *object) {
}

void TTValue::OnInit(TVisionaireObject *object) {
}

void TTWaySystem::OnCreate(TVisionaireObject *object) {
}

void TTWaySystem::OnInit(TVisionaireObject *object) {
}

} // End of namespace Visionnaire
