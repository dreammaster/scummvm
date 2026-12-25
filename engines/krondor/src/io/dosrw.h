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
 * @file    DOSRW.H
 * @brief   Raw chunked DOS file I/O over a DOS handle (INT 21h AH=3Fh/40h).
 *
 * Thin wrappers, implemented in `DOSRW.ASM`, that transfer up to a `long` byte
 * count in <=0x7FFF-byte chunks (DOS cannot do a single >64 KB transfer) through
 * a raw DOS file descriptor — bypassing the CRT and the resource layer. Used by
 * the save-game file copier.
 */
#ifndef BAK_DOSRW_H
#define BAK_DOSRW_H

namespace Krondor {
namespace Src {

/**
 * @brief Read up to @p count bytes from DOS handle @p fd into @p buf
 *        (INT 21h AH=3Fh), chunked for transfers over 64 KB.
 * @param buf   Far destination buffer.
 * @param count Byte count to read.
 * @param fd    Open DOS file handle.
 * @return Bytes actually read, or 0 on error.
 */
extern long dos_read(unsigned char *buf, long count, int fd);

/**
 * @brief Write up to @p count bytes from @p buf to DOS handle @p fd
 *        (INT 21h AH=40h), chunked for transfers over 64 KB.
 * @param buf   Far source buffer.
 * @param count Byte count to write.
 * @param fd    Open DOS file handle.
 * @return Bytes actually written, or 0 on error.
 */
extern long dos_write(unsigned char *buf, long count, int fd);

} // namespace Src
} // namespace Krondor

#endif
