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

; D_2A81.ASM — data/BSS-only resident TU anchor (segment 2a81, before SCREEN.C)
;
; Emits a zero-length resident CODE segment, immediately before SCREEN.C in
; segment 2a81. Its link-order POSITION and COUNT are load-bearing: TLINK emits
; one FBOV _EXEINFO_ record per distinctly-named final segment, so without this
; module the FBOV table is 8 bytes short and everything below it (stub band,
; DGROUP) para-shifts.
;
; The empty CODE segment is WORD-aligned: TLINK aligns even a zero-length
; segment, so the single 0x00 pad before the following C unit comes from this
; segment's word A-field. The segment name must NOT be S2A81_TEXT — that would
; public-combine into SCREEN.C's record instead of emitting its own.

	.286

D2A81_TEXT	segment word public use16 'CODE'
D2A81_TEXT	ends

	end
