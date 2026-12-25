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

#ifndef BAK_FARTHUNK_H
#define BAK_FARTHUNK_H

#include "common/file.h"
#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int my_open2(char *filename, int oflag);
extern int my_open3(char *filename, int oflag, int pmode);
extern int my_close(int fd);
extern int my_read(int fd, void *buf, unsigned int count);
extern Common::File *my_fopen(char *filename, char *mode);
extern int my_fseek(Common::File *stream, long offset, int whence);
extern long my_ftell(Common::File *stream);
extern int my_fread(void *ptr, int size, int count, Common::File *stream);
extern int my_fwrite(void *ptr, int size, int count, Common::File *stream);
extern int my_fputc(int c, Common::File *stream);
extern void my_rewind(Common::File *stream);
extern int fclose_far(Common::File *stream);
extern void *my_malloc(unsigned int size);
extern void my_free(void *ptr);
extern char *my_strcat(char *dest, char *src);
extern char *my_strcpy(char *dest, char *src);
extern char *my_strchr(char *s, int c);
extern void *my_calloc(unsigned int nitems, unsigned int size);
extern void my_fgetc(Common::File *f);

} // namespace Src
} // namespace Krondor

#endif
