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

#include "visionnaire/vsplayer/t_game_client_sdk.h"

namespace Visionnaire {

void TSteamSDK::DeleteCloudSavegame(const wxString &/*fileName*/) {
}

bool TSteamSDK::GetStatus() const {
	return false;
}

void TSteamSDK::Update() {
}

bool TGalaxySDK::IsActive() const {
	return false;
}

void TGalaxySDK::Update() {
}

int TSteamSDK::GetStat(const wxString &/*name*/) {
	return 0;
}

bool TSteamSDK::SetStat(const wxString &/*name*/, int /*value*/) {
	return false;
}

bool TSteamSDK::ResetStats(bool /*achievementsToo*/) {
	return false;
}

bool TSteamSDK::GetAchievement(const wxString &/*name*/) {
	return false;
}

bool TSteamSDK::SetAchievement(const wxString &/*name*/) {
	return false;
}

bool TSteamSDK::ClearAchievement(const wxString &/*name*/) {
	return false;
}

bool TSteamSDK::ActivateGameOverlayToWebPage(const wxString &/*url*/) {
	return false;
}

int TGalaxySDK::GetStat(const wxString &/*name*/) {
	return 0;
}

bool TGalaxySDK::SetStat(const wxString &/*name*/, int /*value*/) {
	return false;
}

bool TGalaxySDK::ResetStatsAndAchievements() {
	return false;
}

bool TGalaxySDK::GetAchievement(const wxString &/*name*/) {
	return false;
}

bool TGalaxySDK::SetAchievement(const wxString &/*name*/) {
	return false;
}

bool TGalaxySDK::ClearAchievement(const wxString &/*name*/) {
	return false;
}

bool TGalaxySDK::GetStatus(bool /*ready*/) const {
	return false;
}

bool TGalaxySDK::InitSDK(const wxString &/*clientId*/, const wxString &/*clientSecret*/) {
	return false;
}

bool TGalaxySDK::ActivateGameOverlayToWebPage(const wxString &/*url*/) {
	return false;
}

TGameClientSDK::TGameClientSDK() : _steam(new TSteamSDK()), _galaxy(new TGalaxySDK()) {
}

TGameClientSDK::~TGameClientSDK() {
	delete _steam;
	delete _galaxy;
}

int TGameClientSDK::GetStat(const wxString &name) {
	int result = 0;

	if (_steam->GetStatus())
		result = _steam->GetStat(name);

	if (_galaxy->IsActive())
		return _galaxy->GetStat(name);

	return result;
}

bool TGameClientSDK::SetStat(const wxString &name, int value) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->SetStat(name, value);

	if (_galaxy->IsActive())
		return _galaxy->SetStat(name, value);

	return result;
}

bool TGameClientSDK::ResetStats(bool achievementsToo) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->ResetStats(achievementsToo);

	if (_galaxy->IsActive())
		return _galaxy->ResetStatsAndAchievements();

	return result;
}

bool TGameClientSDK::GetAchievement(const wxString &name) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->GetAchievement(name);

	if (_galaxy->IsActive())
		return _galaxy->GetAchievement(name);

	return result;
}

bool TGameClientSDK::SetAchievement(const wxString &name) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->SetAchievement(name);

	if (_galaxy->IsActive())
		return _galaxy->SetAchievement(name);

	return result;
}

bool TGameClientSDK::ClearAchievement(const wxString &name) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->ClearAchievement(name);

	if (_galaxy->IsActive())
		return _galaxy->ClearAchievement(name);

	return result;
}

bool TGameClientSDK::GetStatus(TGameClientType type) {
	switch (type) {
	case kGameClientSteamInitialized:
		return _steam->GetStatus();
	case kGameClientGalaxyInitialized:
		return _galaxy->IsActive() && _galaxy->GetStatus(false);
	case kGameClientGalaxyReady:
		return _galaxy->IsActive() && _galaxy->GetStatus(true);
	default:
		return false;
	}
}

bool TGameClientSDK::ActivateGameOverlayToWebPage(const wxString &url) {
	bool result = false;

	if (_steam->GetStatus())
		result = _steam->ActivateGameOverlayToWebPage(url);

	if (_galaxy->IsActive())
		return _galaxy->ActivateGameOverlayToWebPage(url);

	return result;
}

} // End of namespace Visionnaire
