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

#ifndef BAK_VIDVTBL_H
#define BAK_VIDVTBL_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

typedef unsigned long (*AllocFarFn)(unsigned long size, unsigned short unused,
									unsigned short flags);
typedef int (*FreememFn)(unsigned long ptr);
typedef int (*ReadFarThunkFn)(int fd, void *buf, unsigned int count);
typedef int (*CloseFarThunkFn)(int fd);
typedef void *(*MallocFarFn)(unsigned int size);
typedef void *(*CallocFarThunkFn)(unsigned int nitems, unsigned int size);
typedef void (*FreeThunkFn)(void *ptr);
typedef char *(*StrcatFarFn)(char *dest, char *src);
typedef char *(*StrcpyFarFn)(char *dest, char *src);
typedef char *(*StrchrFarFn)(char *s, int c);
typedef void (*GfxDefaultFn)(int arg0, int arg1, int arg2);

typedef int (*BakFcloseFn)(ResFile *file);
typedef int (*BakFgetcFn)(ResFile *file);
typedef ResFile *(*BakFopenFn)(char *filename, char *mode);
typedef int (*BakFreadFn)(void *ptr, int size, int count, ResFile *file);
typedef int (*BakFseekFn)(ResFile *file, int offset_lo, int offset_hi, int whence);
typedef int (*BakFtellFn)(ResFile *file);
typedef int (*BakFwriteFn)(void *ptr, int size, int count, ResFile *file);
typedef int (*BakPutcFn)(int c, ResFile *file);
typedef void (*BakRewindFn)(ResFile *file);

typedef struct VideoDriverImports {
	AllocFarFn *alloc_far;
	FreememFn *_freemem;
	ReadFarThunkFn *_read_far_thunk;
	BakFseekFn *res_fseek;
	BakFtellFn *res_ftell;
	BakFwriteFn *res_fwrite;
	BakPutcFn *res_putc;
	BakRewindFn *res_rewind;
	CloseFarThunkFn *_close_far_thunk;
	BakFopenFn *res_fopen;
	BakFreadFn *res_fread;
	BakFcloseFn *res_fclose;
	MallocFarFn *malloc_far;
	CallocFarThunkFn *calloc_far_thunk;
	BakFgetcFn *res_fgetc;
	FreeThunkFn *free_thunk;
	StrcatFarFn *strcat_far;
	StrcpyFarFn *strcpy_far;
	StrchrFarFn *strchr_far;
} VideoDriverImports;

extern GfxDefaultFn *g_gfx_default_fptr;
extern VideoDriverImports g_video_driver_imports;

} // namespace Src
} // namespace Krondor

#endif
