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

/**
 * @file  defines.h
 * @brief Combat-actor flag bits, DOS interrupt-vector numbers and INT 24h
 *        return codes.
 */
#ifndef BAK_DEFINES_H
#define BAK_DEFINES_H

namespace Krondor {
namespace Src {

#define CAF_READY 0x01
#define CAF_DEAD 0x02
#define CAF_DEFEND_CMD 0x04
#define CAF_PARRY 0x08
#define CAF_FLEE 0x10
#define CAF_POISON 0x20
#define CAF_KNOCKBACK 0x40
#define CAF_AI_SUMMON 0x80

/** @brief INT 21h — the DOS function-request dispatcher (AH selects the service). */
#define INT_DOS 0x21
/** @brief INT 24h — the DOS critical-error (Abort/Retry/Fail) handler vector. */
#define INT_CRITICAL_ERROR 0x24
/** @brief INT 67h — the EMS (expanded-memory) driver entry vector. */
#define INT_EMS 0x67

/** @brief INT 24h return code (in AL): ignore the error and continue. */
#define INT24_IGNORE 0
/** @brief INT 24h return code (in AL): retry the failed DOS operation. */
#define INT24_RETRY 1
/** @brief INT 24h return code (in AL): abort the program. */
#define INT24_ABORT 2
/** @brief INT 24h return code (in AL): fail the DOS call, returning an error. */
#define INT24_FAIL 3

} // namespace Src
} // namespace Krondor

#endif
