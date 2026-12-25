; ScummVM - Graphic Adventure Engine
;
; ScummVM is the legal property of its developers, whose names
; are too numerous to list here. Please refer to the COPYRIGHT
; file distributed with this source distribution.
;
; This program is free software: you can redistribute it and/or modify
; it under the terms of the GNU General Public License as published by
; the Free Software Foundation, either version 3 of the License, or
; (at your option) any later version.
;
; This program is distributed in the hope that it will be useful,
; but WITHOUT ANY WARRANTY; without even the implied warranty of
; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
; GNU General Public License for more details.
;
; You should have received a copy of the GNU General Public License
; along with this program.  If not, see <http://www.gnu.org/licenses/>.
;

; gstate.inc - the engine GameState as a TASM STRUC. Field names match the C
; struct in structs.h - keep the two in lockstep. Storage is _g_gameState (in
; its owning C unit). Reference a field as [reg].GameState.<f>
; or [_g_gameState + GameState.<f>]. Hand-maintained.

ifndef __GAMESTATE_INC__
__GAMESTATE_INC__ equ 1

GameState	struc
nChapter	dw	?
nParty_gold	dd	?
game_time	dd	?
dwLastActionTimeSnapshot	dd	?
bCombatExitRequest	db	?
nWorldLoopExitRequest	db	?
rsvd_10	db	1 dup(?)
nPrevZoneId	db	?
nZoneId	db	?
nPlayerTileX	db	?
nPlayerTileY	db	?
zoneDefaultCameraPos	db	8 dup(?)
rsvd_1d	db	4 dup(?)
wZoneDefaultCameraHeading	dw	?
abTeleportRecord	db	11 dup(?)
nLastSeenStepSpeed	dw	?
nLastSeenGridStride	dw	?
nWorldStepPending	dw	?
nWorldStepTickCount	db	?
world_step_tick	dw	?
lInsetCameraPosZ	dd	?
characterNames	db	60 dup(?)
characters	db	570 dup(?)
partySize	db	?
activeParty	db	3 dup(?)
shared_inventory	db	4 dup(?)
ground_pile	db	4 dup(?)
bPartyDirtyFlags	db	?
dwPopup_retry_state	dw	?
aSkillTrainRate	dw	6 dup(?)
abActorStatusRanks	db	42 dup(?)
aActorStatModifiers	db	672 dup(?)
nEvtArgActor0	dw	?
nEvtArgActor1	dw	?
nEvtArgStat	dw	?
rsvd_59c	db	2 dup(?)
nEvtArgCount	dw	?
nEvtArgAux1	dw	?
nEvtArgItemId	dw	?
nEvtArgDlgResult	dw	?
lEvtArgGoldCost	dd	?
lEvtArgValue	dd	?
lEvtArgAuxValue	dd	?
nTimerEventPoolCount	dw	?
aTimerEventPool	db	160 dup(?)
wPalEventMask	dw	?
nSpellMenuCasterSlot	dw	?
nSpellMenuPreselect	dw	?
nPalFadeDirty	dw	?
nPrevWorldBrightness	dw	?
world_brightness	dw	?
nPalDaynightDelta	dw	?
nPalAreaBrightness	dw	?
nPalBrightnessBoost	dw	?
nPalBlendWeight	dw	?
objfixed_location_cache	db	22 dup(?)
event_bitmap_lo	db	1063 dup(?)
event_bitmap_hi	db	50 dup(?)
GameState	ends

	extrn	_g_gameState:byte
endif
