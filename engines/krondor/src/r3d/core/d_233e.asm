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

; D_233E.ASM -- data/BSS-only TU anchor (segment 233e, before R3D.ASM)
;
; Contributes a zero-length resident CODE record immediately before R3D.ASM's
; record in segment 233e. TLINK emits one _EXEINFO_ record per distinctly-named
; final segment; this empty record's POSITION and COUNT are load-bearing --
; without it the FBOV _SEGTABLE_ is 8 bytes short and everything below it (stub
; band, DGROUP) para-shifts.
;
; The empty byte-aligned CODE segment must NOT be named S233E_TEXT -- that would
; public-combine into the unit's own record instead of emitting its own record.
;
; It also declares an EMPTY word-aligned S233E_TEXT (matching R3D.ASM's SEGDEF)
; to open that segment ahead of R3D.ASM's later contribution; the empty
; declaration public-combines with it, so the segtable shows exactly one D233E
; empty record + one S233E record.

	.286

D233E_TEXT	segment byte public use16 'CODE'
D233E_TEXT	ends

S233E_TEXT	segment word public use16 'CODE'
S233E_TEXT	ends

	end
