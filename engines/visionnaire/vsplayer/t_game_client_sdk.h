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

#ifndef VISIONNAIRE_VSPLAYER_T_GAME_CLIENT_SDK_H
#define VISIONNAIRE_VSPLAYER_T_GAME_CLIENT_SDK_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TSteamSDK {
public:
	TSteamSDK() = default;

	bool GetStatus() const;
	// The stats and achievements of the player in Steam, and a web page in the overlay.
	int GetStat(const wxString &name);
	bool SetStat(const wxString &name, int value);
	bool ResetStats(bool achievementsToo);
	bool GetAchievement(const wxString &name);
	bool SetAchievement(const wxString &name);
	bool ClearAchievement(const wxString &name);
	bool ActivateGameOverlayToWebPage(const wxString &url);
	void DeleteCloudSavegame(const wxString &fileName);
	void Update();
};

class TGalaxySDK {
public:
	TGalaxySDK() = default;

	bool IsActive() const;
	void Update();
	// The same for GOG Galaxy.
	int GetStat(const wxString &name);
	bool SetStat(const wxString &name, int value);
	bool ResetStatsAndAchievements();
	bool GetAchievement(const wxString &name);
	bool SetAchievement(const wxString &name);
	bool ClearAchievement(const wxString &name);
	/** Whether Galaxy is initialised (`ready` false) or ready for requests (`ready` true). */
	bool GetStatus(bool ready) const;
	bool ActivateGameOverlayToWebPage(const wxString &url);
	/** Starts Galaxy with the client id and secret of the game. */
	bool InitSDK(const wxString &clientId, const wxString &clientSecret);
};

/** What TGameClientSDK::GetStatus() asks about. */
enum TGameClientType {
	kGameClientNone = 0,
	kGameClientSteamInitialized = 1,
	kGameClientGalaxyInitialized = 2,
	kGameClientGalaxyReady = 3
};

class TGameClientSDK {
public:
	TGameClientSDK();
	virtual ~TGameClientSDK();

	TSteamSDK *GetSteam() const {
		return _steam;
	}
	TGalaxySDK *GetGalaxy() const {
		return _galaxy;
	}

	// Each asks Steam (when it is active) and then Galaxy (when it is active); an active Galaxy has the last
	// word.
	int GetStat(const wxString &name);
	bool SetStat(const wxString &name, int value);
	bool ResetStats(bool achievementsToo);
	bool GetAchievement(const wxString &name);
	bool SetAchievement(const wxString &name);
	bool ClearAchievement(const wxString &name);
	bool GetStatus(TGameClientType type);
	bool ActivateGameOverlayToWebPage(const wxString &url);

private:
	TSteamSDK *_steam;
	TGalaxySDK *_galaxy;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_T_GAME_CLIENT_SDK_H
